#pragma once

#include "raylib.h"

// event types that can be sent to listeners
enum class EventType { ShotFired, BallHitWall, BallHitByBullet, BallInHole };

struct Event
{
    EventType type;
    Vector2   position = { 0, 0 };   // where it happened
    float     strength = 0.0f;       // how hard, where that makes sense (shot power 0..1)
};

// Anything that wants to react to events implements this.
class EventListener
{
public:
    virtual ~EventListener() = default;
    virtual void OnEvent(const Event& event) = 0;
};
