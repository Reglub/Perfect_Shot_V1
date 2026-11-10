#pragma once

#include "raylib.h"

// Something placed in a level that blocks the ball.
// Rectangles (walls, blocks) and circles (bumpers).
// Obstacles can also move back and forth or spin. They start moving as soon
// as the level starts and keep going between attempts.
class Obstacle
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

    void SetTime(float seconds);   // Moves the obstacle to where it should be at this time
    void Draw() const;

    Shape   GetShape() const { return m_shape; }
    Vector2 GetCenter() const { return m_center; }
    Vector2 GetHalfSize() const { return m_halfSize; }   // Valid when Shape::Rectangle
    float   GetRadius() const { return m_radius; }       // Valid when Shape::Circle
    float   GetAngle() const { return m_angle; }         // Radians, clockwise

    // How fast the obstacle's surface is moving at a point (pixels per second)
    Vector2 GetVelocityAt(Vector2 point) const;

private:
    Obstacle() = default;   // Use MakeRect / MakeCircle instead

    Shape   m_shape = Shape::Rectangle;
    Vector2 m_center = { 0, 0 };
    Vector2 m_halfSize = { 0, 0 };
    float   m_radius = 0.0f;
    float   m_angle = 0.0f;
    Color   m_color = DARKGRAY;

    // Movement
    Vector2 m_start = { 0, 0 };      // Centre at time 0
    Vector2 m_offset = { 0, 0 };
    float   m_period = 0.0f;         // 0 = doesn't slide
    float   m_startAngle = 0.0f;
    float   m_spin = 0.0f;           // Radians per second
    Vector2 m_velocity = { 0, 0 };   // Current sliding velocity
};