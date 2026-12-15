#include "hole.h"
#include "ball.h"

#include "core/config.h"

#include "raymath.h"
#include <algorithm>

Hole::Hole(Vector2 center, float radius)
    : Actor(center), m_radius(radius)
{
}

void Hole::OnEvent(const Event& event)
{
    if (event.type != EventType::PawnSpawned) return;

    // Pawns are balls. Keeping them as balls lets the hole ask how fast they're going.
    // dynamic_cast returns nullptr if it isn't a Ball, so anything else is ignored safely.
    if (const Ball* ball = dynamic_cast<const Ball*>(event.actor)) m_pawns.push_back(ball);
}

void Hole::Tick(float)
{
    // A ball drops in once its centre is over the hole (from shapes_collision_area: a yes/no test)
    // and it's slow enough. The hole only reports it; the match decides whether it counts.
    std::vector<const Ball*> inside;
    for (const Ball* ball : m_pawns)
    {
        if (!CheckCollisionPointCircle(ball->GetPosition(), GetPosition(), m_radius)) continue;

        // Already dropped in: keep remembering it, but don't announce it again
        const bool dropped = std::find(m_inside.begin(), m_inside.end(), ball) != m_inside.end();
        if (dropped) { inside.push_back(ball); continue; }

        // Too fast: it rolls over the hole. It isn't remembered, so if it slows down
        // while still over the hole, it drops in on that step.
        if (Vector2Length(ball->GetVelocity()) > Config::HoleMaxSpeed) continue;

        inside.push_back(ball);
        Emit(Event{ EventType::BallInHole, ball->GetPosition(), 0.0f, 0.0f, ball });
    }
    m_inside = std::move(inside);
}
void Hole::Draw() const
{
    DrawCircleV(GetPosition(), m_radius, BLACK);
    DrawCircleLinesV(GetPosition(), m_radius + 3.0f, DARKGRAY);
}