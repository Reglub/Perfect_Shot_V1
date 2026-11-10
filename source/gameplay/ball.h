#pragma once

#include "raylib.h"

// The player's ball. Top-down, with friction: once launched it slows down over time.
// It only moves and draws itself; all bouncing is handled in physics.cpp.
class Ball
{
public:
    Ball(Vector2 position, float radius = 20.0f, Color color = MAROON);

    void Move(float deltaTime);   // Move along the current velocity and turn by the spin
    void Draw() const;

    void Launch(Vector2 velocity) { m_velocity = velocity; }  // Pixels per second
    void Stop() { m_velocity = Vector2{ 0, 0 }; m_angularVelocity = 0.0f; }
    void SetPosition(Vector2 position) { m_position = position; }
    void SetVelocity(Vector2 velocity) { m_velocity = velocity; }
    void SetAngularVelocity(float radiansPerSecond) { m_angularVelocity = radiansPerSecond; }

    Vector2 GetPosition() const { return m_position; }
    Vector2 GetVelocity() const { return m_velocity; }
    float   GetRadius() const { return m_radius; }
    float   GetAngularVelocity() const { return m_angularVelocity; }   // Radians per second, clockwise is positive
	Color   GetColor() const { return m_color; }

private:
    Vector2 m_position;
    Vector2 m_velocity = { 0, 0 };
    float   m_radius;
    float   m_angle = 0.0f;             // Radians, only used for drawing
    float   m_angularVelocity = 0.0f;   // Radians per second
    Color   m_color;
};
