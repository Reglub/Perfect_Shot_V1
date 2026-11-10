#include "ball.h"
#include "ui/theme.h"
#include "raymath.h"

Ball::Ball(Vector2 position, float radius, Color color)
    : m_position(position), m_radius(radius), m_color(color)
{
}

void Ball::Move(float deltaTime)
{
    // Speed is in pixels per second, independent of frame rate
    m_position.x += m_velocity.x * deltaTime;
    m_position.y += m_velocity.y * deltaTime;
    m_angle += m_angularVelocity * deltaTime;
}

void Ball::Draw() const
{
    DrawCircleV(m_position, m_radius, m_color);
    const Vector2 edge = Vector2Rotate(Vector2{ m_radius * 0.8f, 0 }, m_angle);
    DrawLineEx(Vector2Subtract(m_position, edge), Vector2Add(m_position, edge), 3.0f, Fade(WHITE, 0.6f));
}