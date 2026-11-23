#include "gameplay/match.h"
#include "gameplay/levelLoader.h"
#include "gameplay/surface.h"
#include "actors/ball.h"
#include "actors/bullet.h"
#include "ui/highScore.h"
#include "physics/spinPhysics.h"

#include "raymath.h"

#include <algorithm>

Match::Match(int levelNumber, HighScores& scores)
    : m_scores(scores)
    , m_levelNumber(levelNumber)
    , m_level(LevelLoader::Load(levelNumber))
{
    // The ball goes in last, so it's on top of everything in the level
    m_ball = &m_level.Spawn<Ball>(m_level.GetTeePosition());

    AddEdgeWalls();
    AddBodies();

    // Tell the level who the player's ball is (the hole and turrets need to know)
    Publish(Event{ EventType::PawnSpawned, m_ball->GetPosition(), 0.0f, 0.0f, m_ball });
    Deliver();
}

//------------------------------------------------------------------------------------
// Setting up physics
//------------------------------------------------------------------------------------

// Four thick walls just outside the level's edges
void Match::AddEdgeWalls()
{
    const Rectangle b = m_level.GetBounds();
    const float t = EdgeThickness;

    CollisionShape across;   // above and below
    across.kind = CollisionShape::Kind::Box;
    across.halfSize = Vector2{ b.width / 2.0f + t, t / 2.0f };

    CollisionShape upright;  // left and right
    upright.kind = CollisionShape::Kind::Box;
    upright.halfSize = Vector2{ t / 2.0f, b.height / 2.0f + t };

    const float midX = b.x + b.width / 2.0f;
    const float midY = b.y + b.height / 2.0f;
    m_physics.AddBody(BodyType::Static, across, Vector2{ midX, b.y - t / 2.0f });
    m_physics.AddBody(BodyType::Static, across, Vector2{ midX, b.y + b.height + t / 2.0f });
    m_physics.AddBody(BodyType::Static, upright, Vector2{ b.x - t / 2.0f, midY });
    m_physics.AddBody(BodyType::Static, upright, Vector2{ b.x + b.width + t / 2.0f, midY });
}

// Each actor says what body it wants (GetCollision); the match makes it and remembers it on the actor.
// Done once, when the level starts. (Bullets, the only actors spawned later, don't have bodies.)
void Match::AddBodies()
{
    for (auto& actor : m_level.GetActors())
    {
        const Collision collision = actor->GetCollision();
        if (collision.type != BodyType::None)
            actor->SetBody(m_physics.AddBody(collision.type, collision.shape, actor->GetPosition(), actor->GetAngle()));
    }
}

//------------------------------------------------------------------------------------
// Time
//------------------------------------------------------------------------------------

// The screen hands over however long the frame took. The match turns that into whole fixed steps;
// the leftover waits for the next frame.
void Match::Update(float frameTime)
{
    m_unsimulated += frameTime;
    while (m_unsimulated >= FixedStep)
    {
        Step();
        m_unsimulated -= FixedStep;
    }
}

void Match::Step()
{
	TickActors();           // move actors and collect their events
    StepPhysics();          // move physics bodies and handle collisions/overlaps
    Deliver();              // deliver events
	RemoveDestroyed();      // remove actors that left the level or were destroyed
}

// Every actor takes its turn, then the match collects what each one announced
void Match::TickActors()
{
    for (auto& actor : m_level.GetActors())
    {
        actor->Tick(FixedStep);
        for (const Event& event : actor->TakeEvents()) Publish(event);
    }
}

// Physics happens once for the whole level, between the actors deciding where they go (Tick)
// and the rules reacting to what happened (Deliver). Anything it finds out is announced as an event.
void Match::StepPhysics()
{
    // 1. The ground acts on the ball: grip while it slides (that's where topspin and backspin take
       //    effect), rolling friction once it rolls. Also when it's resting: a moving obstacle can push it.
    //    Slopes push it downhill first, so on a gentle slope friction holds it still, and on a steep one
    //    it rolls. The push changes its roll as much as its speed: it rolls downhill, it doesn't slide.
    const SurfaceInfo& ground = GetSurfaceInfo(m_level.SurfaceAt(m_ball->GetPosition()));
    const Vector2 downhill = Vector2Scale(m_level.GetHills().SlopeAt(m_ball->GetPosition()), -SlopeStrength * FixedStep);
    Vector2 velocity = Vector2Add(m_ball->m_velocity, downhill);
    m_ball->m_roll = Vector2Add(m_ball->m_roll, downhill);
    spinPhysics::RollOnGround(velocity, m_ball->m_roll, ground.grip, ground.friction, FixedStep);
    SetBallVelocity(velocity);

    // 2. Obstacles that slide or spin moved themselves in Tick: their bodies follow
    for (auto& actor : m_level.GetActors())
        if (actor->GetBody() != 0 && actor->GetCollision().type == BodyType::Kinematic)
            m_physics.MoveTo(actor->GetBody(), actor->GetPosition(), actor->GetAngle(), FixedStep);

    // 3. Box2D moves the ball: bounces off walls, obstacles and turrets
    if (m_physics.Step(FixedStep)) Publish(Event{ EventType::BallHitWall, m_ball->GetPosition() });

    // 4. The ball catches up with its body
    m_ball->SetPosition(m_physics.GetPosition(m_ball->GetBody()));
    m_ball->SetAngle(m_physics.GetAngle(m_ball->GetBody()));
    m_ball->m_velocity = m_physics.GetVelocity(m_ball->GetBody());

    // 5. Bullets: a ray along the path each one flew this step. It stops at the first thing it
    //    touches. (Bullets have no body: a ray can't skip through a thin wall the way a small fast body can.)
    for (auto& actor : m_level.GetActors())
    {
        Bullet* bullet = dynamic_cast<Bullet*>(actor.get());
        if (bullet == nullptr || bullet->IsDestroyed()) continue;

        const Vector2 to = bullet->GetPosition();
        const Vector2 from = Vector2Subtract(to, Vector2Scale(bullet->GetVelocity(), FixedStep));
        const RayHit hit = m_physics.CastRay(from, to);
        if (!hit.hit) continue;

        bullet->Destroy();
        if (hit.body == m_ball->GetBody()) Publish(Event{ EventType::BallHitByBullet, hit.point });
    }
}

// Remove destroyed actors (and their bodies), and anything that has left the level (except the ball)
void Match::RemoveDestroyed()
{
    const Rectangle bounds = m_level.GetBounds();
    for (auto& actor : m_level.GetActors())
    {
        if (actor.get() != m_ball && !CheckCollisionPointRec(actor->GetPosition(), bounds)) actor->Destroy();
        if (actor->IsDestroyed() && actor->GetBody() != 0)
        {
            m_physics.RemoveBody(actor->GetBody());
            actor->SetBody(0);
        }
    }
    m_level.RemoveDestroyed();
}

//------------------------------------------------------------------------------------
// The shot and the ball
//------------------------------------------------------------------------------------
void Match::LaunchBall(Vector2 direction, float power, Vector2 strike)
{
    if (m_state != State::Aiming) return;   // the match protects its own rules

    // The cue gives the ball its speed, its topspin or backspin, and its side spin, all from one push
    const spinPhysics::Strike hit = spinPhysics::StrikeBall(direction, MaxShotSpeed * power, strike, m_ball->GetRadius());
    SetBallVelocity(hit.velocity);
    m_ball->m_roll = hit.roll;
    m_physics.SetSpin(m_ball->GetBody(), hit.sideSpin);
    m_ball->m_inPlay = true;

    m_state = State::Moving;
    m_strokes++;
    m_shotStart = m_ball->GetPosition();

    Publish(Event{ EventType::ShotFired, m_ball->GetPosition(), power, 0.0f, m_ball });
    Deliver();   // straight away, so the turrets' schedule starts with the shot
}

void Match::SetBallVelocity(Vector2 velocity)
{
    m_physics.SetVelocity(m_ball->GetBody(), velocity);
    m_ball->m_velocity = velocity;
}

void Match::StopBall()
{
    SetBallVelocity(Vector2{ 0, 0 });
    m_ball->m_roll = Vector2{ 0, 0 };
    m_physics.SetSpin(m_ball->GetBody(), 0.0f);
    m_ball->m_inPlay = false;
}

void Match::PlaceBall(Vector2 position)
{
    StopBall();
    m_physics.SetPosition(m_ball->GetBody(), position);
    m_ball->SetPosition(position);
}

//------------------------------------------------------------------------------------
// Rules and events
//------------------------------------------------------------------------------------
void Match::ApplyRules(const Event& event)
{
    switch (event.type)
    {
    case EventType::TurretFired:   // the turret asked; the match decides what a shot creates
        m_level.Spawn<Bullet>(event.position, event.angle, event.strength);
        break;

    case EventType::BallStopped:   // the ball says it's still: make it exactly still, and end a rolling shot
        StopBall();
        if (m_state != State::Moving) break;
        m_state = State::Aiming;
        Publish(Event{ EventType::ShotEnded, m_ball->GetPosition() });
        break;

    case EventType::BallInHole:
        if (m_state != State::Moving) break;
        StopBall();
        m_state = State::Won;

        // save the strokes. Submit returns true if it beat the saved best
        // (it also unlocks the next level in the menu).
        m_newBest = m_scores.Submit(m_levelNumber, m_strokes);
        Publish(Event{ EventType::ShotEnded, m_ball->GetPosition() });
        break;

    case EventType::BallHitByBullet:
        if (m_state != State::Moving) break;

        // +1 penalty stroke, the other bullets go, and back to where this shot was taken
        m_strokes++;
        for (auto& actor : m_level.GetActors())
            if (dynamic_cast<Bullet*>(actor.get()) != nullptr) actor->Destroy();
        PlaceBall(m_shotStart);
        m_state = State::Aiming;
        Publish(Event{ EventType::ShotEnded, m_ball->GetPosition() });
        break;

    default:
        break;
    }
}

// Every event goes to: the rules first, then every actor that listens, then the listeners outside.
// Counted by index, because the rules can add events (ShotEnded) and actors (bullets) on the way.
void Match::Deliver()
{
    for (size_t e = 0; e < m_pending.size(); ++e)
    {
        const Event event = m_pending[e];   // a copy: Publish can grow the list
        ApplyRules(event);

        auto& actors = m_level.GetActors();
        for (size_t a = 0; a < actors.size(); ++a)
            if (auto* listener = dynamic_cast<EventListener*>(actors[a].get())) listener->OnEvent(event);

        for (EventListener* listener : m_listeners) listener->OnEvent(event);
    }
    m_pending.clear();
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------
void Match::DrawGround() const
{
    m_level.DrawGround();
}

void Match::DrawActors() const
{
    for (const auto& actor : m_level.GetActors())
        if (actor.get() != m_ball) actor->Draw();
}