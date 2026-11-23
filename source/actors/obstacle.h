#pragma once

#include "actor.h"

// A wall or bumper that blocks the ball: a rectangle or a circle.
// It can stand still, slide back and forth, or spin. It starts moving as soon
// as the level starts and keeps going between shots.
class Obstacle : public Actor
{
public:
    enum class Shape { Rectangle, Circle };

    // Factory functions make placing obstacles in a level read clearly:
    //   Obstacle::MakeRect(300, 200, 100, 20)
    //   Obstacle::MakeCircle(400, 225, 30)
    static Obstacle MakeRect(float x, float y, float width, float height, Color color = DARKGRAY);
    static Obstacle MakeCircle(float centerX, float centerY, float radius, Color color = DARKGRAY);

    Obstacle& Moving(Vector2 offset, float period);                          // Moves by 'offset' and back every 'period' seconds
    Obstacle& Rotating(float degreesPerSecond, float startDegrees = 0.0f);   // Positive spins clockwise

    void Tick(float dt) override;   // follows its path
    void Draw() const override;
    Collision GetCollision() const override;   // still if it never moves, kinematic if it slides or spins

private:
    Obstacle() = default;   // Use MakeRect / MakeCircle instead

    Shape   m_shape = Shape::Rectangle;
    Vector2 m_halfSize = { 0, 0 };   // Rectangle
    float   m_radius = 0.0f;         // Circle
    Color   m_color = DARKGRAY;

    // Movement
    float   m_time = 0.0f;           // seconds since the level started
    Vector2 m_start = { 0, 0 };      // centre at time 0
    Vector2 m_offset = { 0, 0 };
    float   m_period = 0.0f;         // 0 = doesn't slide
    float   m_startAngle = 0.0f;
    float   m_spin = 0.0f;           // radians per second
};