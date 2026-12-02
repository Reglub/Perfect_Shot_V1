#include "ball.h"
#include "raymath.h"

Ball::Ball(Vector2 position, Color color, float radius)
    : Actor(position), m_radius(radius), m_color(color)
{
}

void Ball::Tick(float dt)
{
    // Its spin must be spent too: topspin can turn a ball that has just stopped against a wall
        // and carry it back.
    const float speed = Vector2Length(m_velocity);
    const bool  spinning = Vector2Length(m_roll) >= StopSpeed;
    m_slowTime = (speed < StopSpeed && !spinning) ? m_slowTime + dt : 0.0f;
    if (m_slowTime >= StopTime && (m_inPlay || speed > 0.0f))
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