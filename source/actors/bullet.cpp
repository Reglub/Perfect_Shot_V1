#include "bullet.h"
#include "gameplay/world.h"
#include "ball.h"
#include "raymath.h"

#include <cmath>

Bullet::Bullet(Vector2 position, float angle, float speed, float radius, Color color)
    : Actor(position, angle), m_radius(radius), m_color(color)
{
    // From shapes_bullet_hell: speed and direction are worked out once at spawn,
    // since bullets never change direction afterwards.
    m_velocity = Vector2{ speed * std::cos(angle), speed * std::sin(angle) };
}

void Bullet::Tick(float dt, World& world)
{
    // Look along the line this bullet is about to travel. The first thing on it stops the bullet.
    const Vector2 next = Vector2Add(GetPosition(), Vector2Scale(m_velocity, dt));
    const LineHit hit = world.CastLine(GetPosition(), next);

    if (!hit.hit)
    {
        SetPosition(next);
        return;
    }

    if (hit.actor != nullptr && hit.actor == world.GetBall())
        world.Emit(EventType::BallHitByBullet, hit.actor->GetPosition());

    Destroy();
}

void Bullet::Draw() const
{
    // From shapes_bullet_hell: DrawCircle() method with an outline
    DrawCircleV(GetPosition(), m_radius, m_color);
    DrawCircleLinesV(GetPosition(), m_radius, BLACK);
}