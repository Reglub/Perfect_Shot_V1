#include "match.h"
#include "levelList.h"
#include "physics/physics.h"
#include "ui/highScore.h"

#include "raymath.h"

Match::Match(int levelNumber, HighScores& scores)
    : m_scores(scores)
    , m_levelNumber(levelNumber)
    , m_level(LevelList::Build(levelNumber))
    , m_ball(m_level.GetTeePosition())
{
}

//------------------------------------------------------------------------------------
// One fixed step
//------------------------------------------------------------------------------------
void Match::Step()
{
    m_level.UpdateTurrets(m_ball);   // turrets aim at the ball
    AdvancePhysics(FixedStep);
    FireTurrets(FixedStep);
    MoveBullets(FixedStep);
    CheckRules();
}

void Match::LaunchBall(Vector2 direction, float power)
{
    if (m_state != State::Aiming) return;   // the match protects its own rules

    m_ball.Launch(Vector2Scale(direction, MaxShotSpeed * power));
    Emit(EventType::ShotFired, m_ball.GetPosition(), power);

    m_state = State::Moving;
    m_strokes++;
    m_shotStart = m_ball.GetPosition();
    m_shotTime = 0.0f;
    m_nextFire = FirstShotDelay;
}

// Obstacles always move. The ball only moves while a shot is in play.
void Match::AdvancePhysics(float dt)
{
    if (m_state == State::Moving)
    {
        if (Physics::Step(m_ball, m_level, m_levelTime, dt))   // true if the ball hit something
            Emit(EventType::BallHitWall, m_ball.GetPosition());
    }
    else
    {
        m_level.SetTime(m_levelTime + dt);
    }
    m_levelTime += dt;
}

// Turrets fire on a fixed schedule from the moment of the shot
void Match::FireTurrets(float dt)
{
    if (m_state != State::Moving) return;

    m_shotTime += dt;
    if (m_shotTime < m_nextFire) return;

    for (const Turret& turret : m_level.GetTurrets())
        m_bullets.Fire(turret.GetBarrelTip(), turret.GetAngle());
    m_nextFire += FireInterval;
}

// Bullets fly in the same fixed steps in every state
void Match::MoveBullets(float dt)
{
    m_bullets.Update(dt);
    Physics::StopBulletsAtObstacles(m_bullets, m_level.GetObstacles());
}

// The rules are only about a ball in flight
void Match::CheckRules()
{
    if (m_state != State::Moving) return;

    // win condition: ball touches the hole
    if (m_level.IsTouchingHole(m_ball))
    {
        m_ball.Stop();
        m_state = State::Won;
        Emit(EventType::BallInHole, m_ball.GetPosition());

        // save the strokes. Submit returns true if it beat the saved best
        // (it also unlocks the next level in the menu).
        m_newBest = m_scores.Submit(m_levelNumber, m_strokes);
    }

    // hit by a bullet = +1 penalty stroke, back to where this shot was taken
    else if (Physics::BulletHitsBall(m_bullets, m_ball))
    {
        Emit(EventType::BallHitByBullet, m_ball.GetPosition());
        m_strokes++;
        m_bullets.Clear();
        PlaceBall(m_shotStart);
    }

    // friction stopped the ball -> aim again from where it rests
    else if (Vector2Length(m_ball.GetVelocity()) == 0.0f)
    {
        m_state = State::Aiming;
    }
}

void Match::PlaceBall(Vector2 position)
{
    m_ball.Stop();
    m_ball.SetPosition(position);
    m_state = State::Aiming;
}

//------------------------------------------------------------------------------------
// Events
//------------------------------------------------------------------------------------
void Match::Emit(EventType type, Vector2 position, float strength)
{
    m_events.push_back(Event{ type, position, strength });
}

// Events are delivered after the steps, never during them
void Match::DeliverEvents()
{
    for (const Event& event : m_events)
        for (EventListener* listener : m_listeners) listener->OnEvent(event);
    m_events.clear();
}