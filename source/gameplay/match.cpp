#include "gameplay/match.h"
#include "gameplay/levelLoader.h"
#include "gameplay/surface.h"
#include "actors/ball.h"
#include "actors/bullet.h"
#include "ui/highScore.h"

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
    AddMissingBodies();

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

// Each actor says what body it wants (GetCollision); the match makes it and remembers it on the actor
void Match::AddMissingBodies()
{
    for (auto& actor : m_level.GetActors())
    {
        if (actor->GetBody() != 0) continue;

        const Collision collision = actor->GetCollision();
        if (collision.type == BodyType::None) continue;

        actor->SetBody(m_physics.AddBody(collision.type, collision.shape, actor->GetPosition(), actor->GetAngle()));
    }
}

//------------------------------------------------------------------------------------
// One fixed step
//------------------------------------------------------------------------------------
void Match::Step()
{
    TickActors();
    MoveKinematicBodies();
    ApplyGroundFriction();
    StepPhysics();
    CheckBulletHits();
    CheckBallStopped();
    Deliver();
    AddMissingBodies();   // for anything spawned this step
    RemoveDestroyed();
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

// Obstacles that slide or spin have just moved themselves in Tick.
// Their bodies are sent to the same place, arriving at the end of this physics step.
void Match::MoveKinematicBodies()
{
    for (auto& actor : m_level.GetActors())
        if (actor->GetBody() != 0 && actor->GetCollision().type == BodyType::Kinematic)
            m_physics.MoveTo(actor->GetBody(), actor->GetPosition(), actor->GetAngle(), FixedStep);
}

// Reduce the ball's speed by the surface's friction, without changing its direction.
// Also when it's not in play: a moving obstacle can push a resting ball.
void Match::ApplyGroundFriction()
{
    const Vector2 velocity = m_physics.GetVelocity(m_ball->GetBody());
    const float speed = Vector2Length(velocity);
    if (speed == 0.0f) return;

    const float friction = GetSurfaceInfo(m_level.SurfaceAt(m_ball->GetPosition())).friction;
    const float ratio = std::max(0.0f, speed - friction * FixedStep) / speed;
    SetBallVelocity(Vector2Scale(velocity, ratio));
}

// Box2D moves the ball (bouncing off walls, obstacles and turrets), then the actors catch up with their bodies
void Match::StepPhysics()
{
    const bool touched = m_physics.Step(FixedStep);

    for (auto& actor : m_level.GetActors())
        if (actor->GetBody() != 0 && actor->GetCollision().type == BodyType::Dynamic)
        {
            actor->SetPosition(m_physics.GetPosition(actor->GetBody()));
            actor->SetAngle(m_physics.GetAngle(actor->GetBody()));
        }
    m_ball->m_velocity = m_physics.GetVelocity(m_ball->GetBody());

    if (touched) Publish(Event{ EventType::BallHitWall, m_ball->GetPosition() });
}

// Each bullet checks the path it flew this step with a ray: it stops at the first thing it touches.
// Bullets have no body: a ray can't miss a thin wall the way a fast small body could.
void Match::CheckBulletHits()
{
    for (auto& actor : m_level.GetActors())
    {
        Bullet* bullet = dynamic_cast<Bullet*>(actor.get());
        if (bullet == nullptr || bullet->IsDestroyed()) continue;

        const Vector2 to = bullet->GetPosition();
        const Vector2 from = Vector2Subtract(to, Vector2Scale(bullet->GetVelocity(), FixedStep));
        const RayHit hit = m_physics.CastRay(from, to);
        if (!hit.hit) continue;

        bullet->Destroy();
        if (hit.body == m_ball->GetBody())
            Publish(Event{ EventType::BallHitByBullet, hit.point });
    }
}

// Slow enough counts as stopped. If a shot was rolling, aim again from where it rests.
void Match::CheckBallStopped()
{
    if (Vector2Length(m_ball->m_velocity) >= StopSpeed) return;

    if (m_state == State::Moving)
    {
        StopBall();
        m_state = State::Aiming;
        Publish(Event{ EventType::ShotEnded, m_ball->GetPosition() });
    }
    else if (m_ball->m_velocity.x != 0.0f || m_ball->m_velocity.y != 0.0f)
    {
        StopBall();   // a resting ball that was nudged (by a moving obstacle) settles again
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
void Match::LaunchBall(Vector2 direction, float power)
{
    if (m_state != State::Aiming) return;   // the match protects its own rules

    SetBallVelocity(Vector2Scale(direction, MaxShotSpeed * power));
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
void Match::Draw() const
{
    m_level.DrawGround();
    for (const auto& actor : m_level.GetActors())
        if (actor.get() != m_ball) actor->Draw();
}