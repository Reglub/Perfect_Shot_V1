#pragma once

#include "actor.h"

// A bullet fired by a turret. It flies in a straight line until it touches something:
// an obstacle, the level's edge, or the ball (which costs a penalty stroke).
// Based on raylib's shapes_bullet_hell example.
class Bullet : public Actor
{
public:
    // Angle in radians, 0 = right, increasing clockwise (same as the turret's angle)
    Bullet(Vector2 position, float angle, float speed, float radius = 6.0f, Color color = RED);

    void Tick(float dt, World& world) override;   // moves, or stops at whatever is in the way
    void Draw() const override;

private:
    Vector2 m_velocity;   // pixels per second
    float m_radius;
    Color m_color;
};