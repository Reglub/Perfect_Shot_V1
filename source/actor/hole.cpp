#include "hole.h"
#include "gameplay/world.h"
#include "ball.h"

Hole::Hole(Vector2 center, float radius)
    : Actor(center), m_radius(radius)
{
}

void Hole::Tick(float, World& world)
{
    const Ball* ball = world.GetBall();

    // From shapes_collision_area: a yes/no overlap test
    const bool inside = ball != nullptr && ball->IsInPlay()
        && CheckCollisionCircles(ball->GetPosition(), ball->GetRadius(), GetPosition(), m_radius);

    if (inside && !m_ballInside) world.Emit(EventType::BallInHole, ball->GetPosition());
    m_ballInside = inside;
}

void Hole::Draw() const
{
    DrawCircleV(GetPosition(), m_radius, BLACK);
    DrawCircleLinesV(GetPosition(), m_radius + 3.0f, DARKGRAY);
}