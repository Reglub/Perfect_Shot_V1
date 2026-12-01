#pragma once

#include "raylib.h"

class Actor;   // just the name, so an event can say which actor it's about

// Everything that can happen in a match. Listeners react to the types they care about.
enum class EventType
{
    PawnSpawned,       // the player's ball was placed in the level      (actor: the ball)
    ShotFired,         // the player hit the ball                        (strength: power 0..1)
    ShotEnded,         // the shot is over: the ball stopped, dropped in, or was sent back
    BallStopped,       // the ball has slowed enough to count as still   (actor: the ball)
    BallHitWall,       // the ball bounced off something
    BallHitByBullet,   // a turret's bullet hit the ball
    BallInHole,        // the ball dropped into the hole
    BallInBlackHole,   // a black hole swallowed the ball
    TurretFired,       // a turret fired                                 (strength: bullet speed, angle: direction)
	KeyCollected,      // the player collected a key
};

struct Event
{
    EventType    type;
    Vector2      position = { 0, 0 };   // where it happened
    float        strength = 0.0f;       // how hard, where that makes sense
    float        angle = 0.0f;          // which way, where that makes sense (radians, clockwise)
    const Actor* actor = nullptr;       // who it's about, where that makes sense
	int 	     channel = 0;           // which actor's channel, where that makes sense
};

// Anything that wants to react to events implements this.
// OnEvent may change only the listener itself: events arrive in the middle of a match step.
class EventListener
{
public:
    virtual ~EventListener() = default;
    virtual void OnEvent(const Event& event) = 0;
};