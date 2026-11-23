#pragma once

#include "raylib.h"

#include "core/event.h"
#include "physics/physics.h"

#include <vector>
#include <utility>

// Anything placed in a level: the ball, obstacles, turrets, bullets, the hole.
// The parent holds what every actor has: a position, an angle, whether it has been
// destroyed, and a way to announce things. Each child brings its own behaviour (Tick)
// and its own look (Draw). An actor that needs to hear events also implements EventListener.
class Actor
{
public:
    explicit Actor(Vector2 position = { 0, 0 }, float angle = 0.0f) : m_position(position), m_angle(angle) {}
    virtual ~Actor() = default;

    virtual void Tick(float /*dt*/) {}   // once per fixed step; most actors do something here
    virtual void Draw() const = 0;       // every actor must be drawable

    Vector2 GetPosition() const { return m_position; }
    float   GetAngle() const { return m_angle; }   // radians, clockwise on screen
    void    SetPosition(Vector2 position) { m_position = position; }
    void    SetAngle(float radians) { m_angle = radians; }

    // How this actor takes part in physics. Most actors don't (the default).
    virtual Collision GetCollision() const { return {}; }
    // How hard this actor pulls the ball at a point, pixels/second per second. Most actors don't pull (the default).
    virtual Vector2 PullAt(Vector2 /*point*/) const { return { 0, 0 }; }
    BodyId GetBody() const { return m_body; }
    void   SetBody(BodyId body) { m_body = body; }   // the match does this when it adds the body

    bool IsDestroyed() const { return m_destroyed; }
    void Destroy() { m_destroyed = true; }   // the match removes it at the end of the step

    // The match collects what this actor announced, after its Tick.
    // Hands over the outbox and leaves an empty one behind.
    std::vector<Event> TakeEvents() { return std::exchange(m_outbox, {}); }

protected:
    void Emit(const Event& event) { m_outbox.push_back(event); }   // announce something

private:
    Vector2 m_position;
    float   m_angle;
    bool    m_destroyed = false;
    BodyId  m_body = 0;    // 0 = no body
    std::vector<Event> m_outbox;   // announced, not yet collected
};