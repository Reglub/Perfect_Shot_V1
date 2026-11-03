#include "obstacle.h"
#include "raymath.h"

#include <cmath>

Obstacle Obstacle::MakeRect(float x, float y, float width, float height, Color color)
{
    Obstacle o;
    o.m_shape = Shape::Rectangle;
    o.m_halfSize = Vector2{ width * 0.5f, height * 0.5f };
    o.m_center = Vector2{ x + o.m_halfSize.x, y + o.m_halfSize.y };   // Stored by centre so it can rotate
    o.m_start = o.m_center;
    o.m_color = color;
    return o;
}

Obstacle Obstacle::MakeCircle(float centerX, float centerY, float radius, Color color)
{
    Obstacle o;
    o.m_shape = Shape::Circle;
    o.m_center = Vector2{ centerX, centerY };
    o.m_start = o.m_center;
    o.m_radius = radius;
    o.m_color = color;
    return o;
}

// Returns itself so it can be chained onto MakeRect / MakeCircle
Obstacle& Obstacle::Moving(Vector2 offset, float period)
{
    m_offset = offset;
    m_period = period;
    SetTime(0.0f);
    return *this;
}

Obstacle& Obstacle::Rotating(float degreesPerSecond, float startDegrees)
{
    m_spin = degreesPerSecond * DEG2RAD;
    m_startAngle = startDegrees * DEG2RAD;
    SetTime(0.0f);   // Start in the right pose straight away
    return *this;
}

void Obstacle::SetTime(float seconds)
{
    // Slide along a cos wave, slowing down smoothly at each end
    if (m_period > 0.0f)
    {
        const float w = 2.0f * PI / m_period;
        const float amount = 0.5f * (1.0f - cosf(w * seconds));
        const float rate = 0.5f * w * sinf(w * seconds);   // How fast 'amount' is changing
        m_center = Vector2Add(m_start, Vector2Scale(m_offset, amount));
        m_velocity = Vector2Scale(m_offset, rate);
    }
    // Spin: turns at a constant speed
    m_angle = m_startAngle + m_spin * seconds;
}

Vector2 Obstacle::GetVelocityAt(Vector2 point) const
{
    // Spinning adds speed at right angles to the centre, faster further out
    const Vector2 r = Vector2Subtract(point, m_center);
    return Vector2{ m_velocity.x - m_spin * r.y, m_velocity.y + m_spin * r.x };
}

void Obstacle::Draw() const
{
    switch (m_shape)
    {
    case Shape::Rectangle:
        // Drawn from its centre so it can rotate around it.
        DrawRectanglePro(Rectangle{ m_center.x, m_center.y, m_halfSize.x * 2.0f, m_halfSize.y * 2.0f },
            m_halfSize, m_angle * RAD2DEG, m_color);
        break;

    case Shape::Circle:
        DrawCircleV(m_center, m_radius, m_color);
        break;
    }
}
