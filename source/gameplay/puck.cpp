#include "puck.h"
#include "ui/theme.h"
#include "raymath.h"

Puck::Puck(Vector2 position, float radius, Color color)
    : m_position(position), m_radius(radius), m_color(color)
{
}

void Puck::Move(float deltaTime)
{
    // Speed is in pixels per second, independent of frame rate
    m_position.x += m_velocity.x * deltaTime;
    m_position.y += m_velocity.y * deltaTime;
    m_angle += m_angularVelocity * deltaTime;   // No friction, so spin never slows down
}

void Puck::Draw() const
{
    DrawCircleV(m_position, m_radius, Theme::AccentColor());

    // A stripe across the puck to make it easier to see it spin
    const Vector2 edge = Vector2Rotate(Vector2{ m_radius * 0.8f, 0 }, m_angle);
    DrawLineEx(Vector2Subtract(m_position, edge), Vector2Add(m_position, edge), 3.0f, Fade(WHITE, 0.6f));
}