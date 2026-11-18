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

    // Tell the level who the player's ball is (the hole and turrets need to know)
    Publish(Event{ EventType::PawnSpawned, m_ball->GetPosition(), 0.0f, 0.0f, m_ball });
    Deliver();
}

//------------------------------------------------------------------------------------
// One fixed step
//------------------------------------------------------------------------------------
void Match::Step()
{
    TickActors();
    ApplyGroundFriction();
    MoveBall();
    CheckBulletHits();
    CheckBallStopped();
    Deliver();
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

// Reduce the ball's speed by the surface's friction, without changing its direction
void Match::ApplyGroundFriction()
{
    if (!m_ball->IsInPlay()) return;

    const float friction = GetSurfaceInfo(m_level.SurfaceAt(m_ball->GetPosition())).friction;
    const float speed = Vector2Length(m_ball->m_velocity);
    if (speed == 0.0f) return;

    const float ratio = std::max(0.0f, speed - friction * FixedStep) / speed;
    m_ball->m_velocity = Vector2Scale(m_ball->m_velocity, ratio);
}

// TEMP: until Box2D, the ball rolls in a straight line and only bounces off the level's edge.
// It passes through obstacles.
void Match::MoveBall()
{
    if (!m_ball->IsInPlay()) return;

    Vector2 position = Vector2Add(m_ball->GetPosition(), Vector2Scale(m_ball->m_velocity, FixedStep));
    const Rectangle bounds = m_level.GetBounds();
    const float r = m_ball->GetRadius();

    if (position.x < bounds.x + r || position.x > bounds.x + bounds.width - r)
    {
        m_ball->m_velocity.x = -m_ball->m_velocity.x;
        position.x = std::clamp(position.x, bounds.x + r, bounds.x + bounds.width - r);
        Publish(Event{ EventType::BallHitWall, position });
    }
    if (position.y < bounds.y + r || position.y > bounds.y + bounds.height - r)
    {
        m_ball->m_velocity.y = -m_ball->m_velocity.y;
        position.y = std::clamp(position.y, bounds.y + r, bounds.y + bounds.height - r);
        Publish(Event{ EventType::BallHitWall, position });
    }
    m_ball->SetPosition(position);
}

// TEMP: until Box2D, a bullet hits the ball when their circles overlap.
// Box2D will report this as a contact instead.
void Match::CheckBulletHits()
{
    if (!m_ball->IsInPlay()) return;

    for (auto& actor : m_level.GetActors())
    {
        Bullet* bullet = dynamic_cast<Bullet*>(actor.get());
        if (bullet == nullptr || bullet->IsDestroyed()) continue;

        if (CheckCollisionCircles(bullet->GetPosition(), bullet->GetRadius(), m_ball->GetPosition(), m_ball->GetRadius()))
        {
            bullet->Destroy();
            Publish(Event{ EventType::BallHitByBullet, m_ball->GetPosition() });
            return;   // one hit is enough
        }
    }
}

// Friction stopped the ball -> aim again from where it rests
void Match::CheckBallStopped()
{
    if (m_state != State::Moving || Vector2Length(m_ball->m_velocity) >= StopSpeed) return;

    StopBall();
    m_state = State::Aiming;
    Publish(Event{ EventType::ShotEnded, m_ball->GetPosition() });
}

// Remove destroyed actors, and anything that has left the level (except the ball)
void Match::RemoveDestroyed()
{
    const Rectangle bounds = m_level.GetBounds();
    for (auto& actor : m_level.GetActors())
        if (actor.get() != m_ball && !CheckCollisionPointRec(actor->GetPosition(), bounds)) actor->Destroy();

    m_level.RemoveDestroyed();
}

//------------------------------------------------------------------------------------
// The shot
//------------------------------------------------------------------------------------
void Match::LaunchBall(Vector2 direction, float power)
{
    if (m_state != State::Aiming) return;   // the match protects its own rules

    m_ball->m_velocity = Vector2Scale(direction, MaxShotSpeed * power);
    m_ball->m_inPlay = true;

    m_state = State::Moving;
    m_strokes++;
    m_shotStart = m_ball->GetPosition();

    Publish(Event{ EventType::ShotFired, m_ball->GetPosition(), power, 0.0f, m_ball });
    Deliver();   // straight away, so the turrets' schedule starts with the shot
}

void Match::StopBall()
{
    m_ball->m_velocity = { 0, 0 };
    m_ball->m_inPlay = false;
}

void Match::PlaceBall(Vector2 position)
{
    StopBall();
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