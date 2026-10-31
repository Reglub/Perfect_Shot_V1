#include "turret.h"

#include <cmath>

Turret::Turret(Vector2 position, float baseRadius, float barrelLength)
    : m_position(position), m_baseRadius(baseRadius), m_barrelLength(barrelLength)
{
}

void Turret::AimAt(Vector2 target)
{
    // Angle from the turret to the target (same maths as the following-eyes example)
    const float dx = target.x - m_position.x;
    const float dy = target.y - m_position.y;
    m_angle = std::atan2(dy, dx);
}

Vector2 Turret::GetBarrelTip() const
{
    // A point barrelLength away from the centre, in the direction the turret faces
    return Vector2{
        m_position.x + m_barrelLength * std::cos(m_angle),
        m_position.y + m_barrelLength * std::sin(m_angle)
    };
}

void Turret::Draw() const
{
    DrawLineEx(m_position, GetBarrelTip(), 10.0f, DARKGRAY);   // Barrel
    DrawCircleV(m_position, m_baseRadius, GRAY);                // Base
    DrawCircleV(m_position, m_baseRadius * 0.4f, DARKGRAY);     // Centre cap
}