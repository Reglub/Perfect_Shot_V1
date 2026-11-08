#pragma once

#include "raylib.h"

// Something placed in a level that blocks the ball.
// For now: rectangles (walls, blocks) and circles (bumpers).
// Collision with the ball will be added once the ball exists.
class Obstacle
{
public:
    enum class Shape { Rectangle, Circle };

    // Factory functions make placing obstacles in a level read clearly:
    //   Obstacle::MakeRect(300, 200, 100, 20)
    //   Obstacle::MakeCircle(400, 225, 30)
    static Obstacle MakeRect(float x, float y, float width, float height, Color color = DARKGRAY);
    static Obstacle MakeCircle(float centerX, float centerY, float radius, Color color = DARKGRAY);

    void Draw() const;

    Shape     GetShape() const { return m_shape; }
    Rectangle GetRect() const { return m_rect; }     // Valid when Shape::Rectangle
    Vector2   GetCenter() const { return m_center; }   // Valid when Shape::Circle
    float     GetRadius() const { return m_radius; }   // Valid when Shape::Circle

private:
    Obstacle() = default;   // Use MakeRect / MakeCircle instead

    Shape     m_shape = Shape::Rectangle;
    Rectangle m_rect = { 0, 0, 0, 0 };
    Vector2   m_center = { 0, 0 };
    float     m_radius = 0.0f;
    Color     m_color = DARKGRAY;
};