#include "hole.h"

Hole::Hole(Vector2 center, float radius)
    : Actor(center), m_radius(radius)
{
}

void Hole::OnEvent(const Event& event)
{
    switch (event.type)
    {
    case EventType::PawnSpawned: m_pawn = event.actor;  break;
    case EventType::ShotFired:   m_shotInPlay = true;   break;
    case EventType::ShotEnded:   m_shotInPlay = false;  break;
    default: break;
    }
}

void Hole::Tick(float)
{
    // The ball drops in once its centre is over the hole (from shapes_collision_area: a yes/no test)
    const bool inside = m_pawn != nullptr && m_shotInPlay
        && CheckCollisionPointCircle(m_pawn->GetPosition(), GetPosition(), m_radius);

    if (inside && !m_pawnInside) Emit(Event{ EventType::BallInHole, m_pawn->GetPosition() });
    m_pawnInside = inside;
}

void Hole::Draw() const
{
    DrawCircleV(GetPosition(), m_radius, BLACK);
    DrawCircleLinesV(GetPosition(), m_radius + 3.0f, DARKGRAY);
}