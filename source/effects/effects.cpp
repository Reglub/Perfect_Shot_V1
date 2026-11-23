#include "effects/effects.h"

// Decides what each event looks like
void Effects::OnEvent(const Event& event)
{
    switch (event.type)
    {
    case EventType::ShotFired:
        m_trail.Clear();   // a new shot starts a new trail
        break;

    case EventType::BallInHole:
        m_particles.Burst(event.position, 40, GOLD);
        break;

    case EventType::BallHitByBullet:
        m_particles.Burst(event.position, 30, RED);
        m_trail.Clear();   // the ball jumps back to where the shot was taken
        break;

    case EventType::BallInBlackHole:
        m_particles.Burst(event.position, 30, PURPLE);
        m_trail.Clear();   // the ball jumps back to where the shot was taken
        break;

    default: break;
    }
}

void Effects::FollowBall(Vector2 position) { m_trail.AddPoint(position); }
void Effects::Update(float deltaTime) { m_particles.Update(deltaTime); }
void Effects::DrawTrail() const { m_trail.Draw(); }
void Effects::DrawBursts() const { m_particles.Draw(); }