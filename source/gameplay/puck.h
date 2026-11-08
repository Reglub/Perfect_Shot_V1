#pragma once

#include "raylib.h"

// The player's puck. Top-down, no friction: once launched it keeps its speed.
// It only moves and draws itself; all bouncing is handled in physics.cpp.
class Puck
{
public:
    Puck(Vector2 position, float radius = 20.0f, Color color = MAROON);

    void Move(float deltaTime);   // Move along the current velocity
    void Draw() const;

    void Launch(Vector2 velocity) { m_velocity = velocity; }  // Pixels per second
    void Stop() { m_velocity = Vector2{ 0, 0 }; }
    void SetPosition(Vector2 position) { m_position = position; }
    void SetVelocity(Vector2 velocity) { m_velocity = velocity; }

    Vector2 GetPosition() const { return m_position; }
    Vector2 GetVelocity() const { return m_velocity; }
    float   GetRadius() const { return m_radius; }
	Color   GetColor() const { return m_color; }

private:
    Vector2 m_position;
    Vector2 m_velocity = { 0, 0 };
    float   m_radius;
    Color   m_color;
};
