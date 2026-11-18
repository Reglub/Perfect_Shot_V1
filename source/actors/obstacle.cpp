#include "obstacle.h"
#include "raymath.h"

#include <cmath>

Obstacle Obstacle::MakeRect(float x, float y, float width, float height, Color color)
{
    Obstacle o;
    o.m_shape = Shape::Rectangle;
    o.m_halfSize = Vector2{ width * 0.5f, height * 0.5f };
    o.m_start = Vector2{ x + o.m_halfSize.x, y + o.m_halfSize.y };   // Stored by centre so it can rotate
    o.SetPosition(o.m_start);
    o.m_color = color;
    return o;
}

Obstacle Obstacle::MakeCircle(float centerX, float centerY, float radius, Color color)
{
    Obstacle o;
    o.m_shape = Shape::Circle;
    o.m_start = Vector2{ centerX, centerY };
    o.SetPosition(o.m_start);
    o.m_radius = radius;
    o.m_color = color;
    return o;
}

// Returns itself so it can be chained onto MakeRect / MakeCircle
Obstacle& Obstacle::Moving(Vector2 offset, float period)
{
    m_offset = offset;
    m_period = period;
    return *this;
}

Obstacle& Obstacle::Rotating(float degreesPerSecond, float startDegrees)
{
    m_spin = degreesPerSecond * DEG2RAD;
    m_startAngle = startDegrees * DEG2RAD;
    SetAngle(m_startAngle);   // Start in the right pose straight away
    return *this;
}

void Obstacle::Tick(float dt)
{
    m_time += dt;

    // Slide along a cos wave, slowing down smoothly at each end
    if (m_period > 0.0f)
    {
        const float w = 2.0f * PI / m_period;
        const float amount = 0.5f * (1.0f - cosf(w * m_time));
        SetPosition(Vector2Add(m_start, Vector2Scale(m_offset, amount)));
    }

    // Spin: turns at a constant speed
    SetAngle(m_startAngle + m_spin * m_time);
}

void Obstacle::Draw() const
{
    const Vector2 center = GetPosition();
    switch (m_shape)
    {
    case Shape::Rectangle:
        // Drawn from its centre so it can rotate around it.
        DrawRectanglePro(Rectangle{ center.x, center.y, m_halfSize.x * 2.0f, m_halfSize.y * 2.0f },
            m_halfSize, GetAngle() * RAD2DEG, m_color);
        break;

    case Shape::Circle:
        DrawCircleV(center, m_radius, m_color);
        break;
    }
}

Collision Obstacle::GetCollision() const
{
    Collision collision;
    const bool moves = (m_period > 0.0f) || (m_spin != 0.0f);
    collision.type = moves ? BodyType::Kinematic : BodyType::Static;

    if (m_shape == Shape::Circle)
    {
        collision.shape.kind = CollisionShape::Kind::Circle;
        collision.shape.radius = m_radius;
    }
    else
    {
        collision.shape.kind = CollisionShape::Kind::Box;
        collision.shape.halfSize = m_halfSize;
    }
    return collision;
}