#pragma once

#include "raylib.h"

class World;

// Anything placed in a level: the ball, obstacles, turrets, bullets, the hole.
// The parent holds what every actor has: a position, an angle, and whether it has
// been destroyed. Each child brings its own behaviour (Tick) and its own look (Draw).
class Actor
{
public:
    explicit Actor(Vector2 position = { 0, 0 }, float angle = 0.0f) : m_position(position), m_angle(angle) {}
    virtual ~Actor() = default;

    virtual void Tick(float /*dt*/, World& /*world*/) {}   // once per fixed step; most actors do something here
    virtual void Draw() const = 0;                         // every actor must be drawable

    Vector2 GetPosition() const { return m_position; }
    float   GetAngle() const { return m_angle; }        // radians, clockwise on screen
    void    SetPosition(Vector2 position) { m_position = position; }
    void    SetAngle(float radians) { m_angle = radians; }

    bool IsDestroyed() const { return m_destroyed; }
    void Destroy() { m_destroyed = true; }       // the world removes it at the end of the step

private:
    Vector2 m_position;
    float   m_angle;
    bool    m_destroyed = false;
};
