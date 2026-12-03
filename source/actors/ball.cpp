#include "ball.h"

#include "raymath.h"

#include <iterator>   // std::size

namespace
{
    // One colour per player, in player order. Picked to stand out on felt, ice and sand.
    const Color PlayerColors[] = { MAROON, BLUE, YELLOW, WHITE };
}

// constructor: a ball is a circle with a colour and a player number
Ball::Ball(Vector2 position, int player, float radius)
    : Actor(position)
    , m_player(player)
    , m_radius(radius)
    , m_color(PlayerColors[player % std::size(PlayerColors)])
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
    const Vector2 center = GetPosition();
    DrawCircleV(center, m_radius + 2.0f, Fade(BLACK, 0.5f));   // a dark rim, so the ball shows on every surface
    DrawCircleV(center, m_radius, m_color);                    // the ball

    // The player's number, turning with the ball so its spin can be seen.
    // Dark on a light ball, light on a dark one (each channel is 0..255, so the three add up to at most 765).
    const char* number = TextFormat("%i", m_player + 1);
    const float size = m_radius * 1.2f;
    const Vector2 textSize = MeasureTextEx(GetFontDefault(), number, size, 1.0f);
    const bool light = m_color.r + m_color.g + m_color.b > 600;
    DrawTextPro(GetFontDefault(), number, center, Vector2Scale(textSize, 0.5f),
        GetAngle() * RAD2DEG, size, 1.0f, light ? BLACK : WHITE);
}

Collision Ball::GetCollision() const
{
    Collision collision;
    collision.type = BodyType::Dynamic;
    collision.shape.kind = CollisionShape::Kind::Circle;
    collision.shape.radius = m_radius;
    return collision;
}