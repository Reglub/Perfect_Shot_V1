#pragma once

#include <vector>
#include "raylib.h"

// Bullets fired by turrets. They fly in a straight line and are removed
// once they leave the screen. Hitting walls or the ball will be added in physics later.
// Based on raylib's shapes_bullet_hell example.
class Bullets
{
public:
    struct Bullet
    {
        Vector2 position;
        Vector2 velocity;   // Pixels per second (the example calls this "acceleration")
        Color   color;
        bool    active;     // The example's "disabled", flipped
    };

    explicit Bullets(float speed = 600.0f, float radius = 6.0f);

    // Angle in radians, 0 = right, increasing clockwise (same as Turret::GetAngle())
    void Fire(Vector2 position, float angle, Color color = RED);

    void Update(float deltaTime);
    void Draw() const;
    void Clear() { m_bullets.clear(); }

    // For collision checks later (physics)
    const std::vector<Bullet>& GetBullets() const { return m_bullets; }
    std::vector<Bullet>& GetBullets() { return m_bullets; }   // lets physics stop bullets
    float GetRadius() const { return m_radius; }

private:
    std::vector<Bullet> m_bullets;
    float m_speed;
    float m_radius;
};