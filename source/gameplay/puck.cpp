#include "puck.h"

Puck::Puck(Vector2 position, float radius, Color color)
    : m_position(position), m_radius(radius), m_color(color)
{
}

void Puck::Move(float deltaTime)
{
    // Speed is in pixels per second, independent of frame rate
    m_position.x += m_velocity.x * deltaTime;
    m_position.y += m_velocity.y * deltaTime;
}

void Puck::Draw() const
{
    DrawCircleV(m_position, m_radius, m_color);
}