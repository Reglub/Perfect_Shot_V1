#include "ball.h"
#include "raymath.h"

Ball::Ball(Vector2 position, float radius, Color color)
    : Actor(position), m_radius(radius), m_color(color)
{
}

void Ball::Draw() const
{
    DrawCircleV(GetPosition(), m_radius, m_color);

    // A line across the ball, so its spin can be seen
    const Vector2 edge = Vector2Rotate(Vector2{ m_radius * 0.8f, 0 }, GetAngle());
    DrawLineEx(Vector2Subtract(GetPosition(), edge), Vector2Add(GetPosition(), edge), 3.0f, Fade(WHITE, 0.6f));
}