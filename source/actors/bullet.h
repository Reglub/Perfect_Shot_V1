#pragma once

#include "actor.h"

// A bullet fired by a turret. It flies in a straight line until it hits something
// or leaves the level. Based on raylib's shapes_bullet_hell example.
class Bullet : public Actor
{
public:
    // Angle in radians, 0 = right, increasing clockwise (same as the turret's angle)
    Bullet(Vector2 position, float angle, float speed, float radius = 6.0f, Color color = RED);

    void Tick(float dt) override;   // flies straight
    void Draw() const override;

    float   GetRadius() const { return m_radius; }
    Vector2 GetVelocity() const { return m_velocity; }   // the match checks the path it just flew

private:
    Vector2 m_velocity;   // pixels per second
    float   m_radius;
    Color   m_color;
};