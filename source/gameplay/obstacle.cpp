#include "obstacle.h"

Obstacle Obstacle::MakeRect(float x, float y, float width, float height, Color color)
{
    Obstacle o;
    o.m_shape = Shape::Rectangle;
    o.m_rect = Rectangle{ x, y, width, height };
    o.m_color = color;
    return o;
}

Obstacle Obstacle::MakeCircle(float centerX, float centerY, float radius, Color color)
{
    Obstacle o;
    o.m_shape = Shape::Circle;
    o.m_center = Vector2{ centerX, centerY };
    o.m_radius = radius;
    o.m_color = color;
    return o;
}

void Obstacle::Draw() const
{
    switch (m_shape)
    {
    case Shape::Rectangle: DrawRectangleRec(m_rect, m_color);             break;
    case Shape::Circle:    DrawCircleV(m_center, m_radius, m_color);     break;
    }
}