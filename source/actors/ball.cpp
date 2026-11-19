#include "ball.h"
#include "raymath.h"

Ball::Ball(Vector2 position, float radius, Color color)
    : Actor(position), m_radius(radius), m_color(color)
{
}

void Ball::Tick(float)
{
    // Slow enough counts as stopped. Announced while a shot is rolling (even if friction took the
    // speed straight to 0), or when a resting ball was nudged and is still creeping.
    const float speed = Vector2Length(m_velocity);
    if (speed < StopSpeed && (m_inPlay || speed > 0.0f))
        Emit(Event{ EventType::BallStopped, GetPosition(), 0.0f, 0.0f, this });
}

void Ball::Draw() const
{
    DrawCircleV(GetPosition(), m_radius, m_color);

    // A line across the ball, so its spin can be seen
    const Vector2 edge = Vector2Rotate(Vector2{ m_radius * 0.8f, 0 }, GetAngle());
    DrawLineEx(Vector2Subtract(GetPosition(), edge), Vector2Add(GetPosition(), edge), 3.0f, Fade(WHITE, 0.6f));
}

Collision Ball::GetCollision() const
{
    Collision collision;
    collision.type = BodyType::Dynamic;
    collision.shape.kind = CollisionShape::Kind::Circle;
    collision.shape.radius = m_radius;
    return collision;
}