#include "hole.h"
#include <algorithm>

Hole::Hole(Vector2 center, float radius)
    : Actor(center), m_radius(radius)
{
}

void Hole::OnEvent(const Event& event)
{
    if (event.type == EventType::PawnSpawned) m_pawns.push_back(event.actor);
}

void Hole::Tick(float)
{
    // A ball drops in once its centre is over the hole (from shapes_collision_area: a yes/no test).
        // The hole only reports it; the match decides whether it counts.
    std::vector<const Actor*> inside;
    for (const Actor* pawn : m_pawns)
    {
        if (!CheckCollisionPointCircle(pawn->GetPosition(), GetPosition(), m_radius)) continue;
        inside.push_back(pawn);

        const bool wasInside = std::find(m_inside.begin(), m_inside.end(), pawn) != m_inside.end();
        if (!wasInside) Emit(Event{ EventType::BallInHole, pawn->GetPosition(), 0.0f, 0.0f, pawn });
    }
    m_inside = std::move(inside);
}

void Hole::Draw() const
{
    DrawCircleV(GetPosition(), m_radius, BLACK);
    DrawCircleLinesV(GetPosition(), m_radius + 3.0f, DARKGRAY);
}