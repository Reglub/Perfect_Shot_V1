#include "gameplay/bullet.h"
#include "core/config.h"

#include <algorithm>
#include <cmath>

Bullets::Bullets(float speed, float radius)
    : m_speed(speed), m_radius(radius)
{
}

void Bullets::Fire(Vector2 position, float angle, Color color)
{
    // From shapes_bullet_hell: speed and direction are worked out once at spawn,
    // since bullets never change direction afterwards.
    // 0 = right, increasing clockwise on screen (y points down).
    Bullet bullet;
    bullet.position = position;
    bullet.velocity = Vector2{ m_speed * cosf(angle), m_speed * sinf(angle) };
    bullet.color = color;
    bullet.active = true;

    m_bullets.push_back(bullet);
}

void Bullets::Update(float deltaTime)
{
    const float width = (float)Config::DesignWidth;
    const float height = (float)Config::DesignHeight;
    const float margin = m_radius * 2.0f;   // Same off-screen margin as the example

    for (Bullet& b : m_bullets)
    {
        // From shapes_bullet_hell: move by velocity (here per second, not per frame)
        b.position.x += b.velocity.x * deltaTime;
        b.position.y += b.velocity.y * deltaTime;

        // From shapes_bullet_hell: disable bullet if out of screen
        if (b.position.x < -margin || b.position.x > width + margin ||
            b.position.y < -margin || b.position.y > height + margin)
        {
            b.active = false;
        }
    }

    // Remove inactive bullets (instead of the example's fixed array of reused slots)
    m_bullets.erase(
        std::remove_if(m_bullets.begin(), m_bullets.end(),
            [](const Bullet& b) { return !b.active; }),
        m_bullets.end());
}

void Bullets::Draw() const
{
    // From shapes_bullet_hell: DrawCircle() method with an outline
    for (const Bullet& b : m_bullets)
    {
        if (!b.active) continue; // hit something this frame, removed on the next Update
        DrawCircleV(b.position, m_radius, b.color);
        DrawCircleLinesV(b.position, m_radius, BLACK);
    }
}