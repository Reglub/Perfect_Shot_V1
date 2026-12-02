#pragma once

#include "raylib.h"

#include <cstdint>

// one sentence: moves bodies and handles collisions using box2d

// Our own handle to a body, so nothing outside physics/ needs Box2D. 0 means "no body".
using BodyId = uint64_t;

// How a body moves
enum class BodyType
{
    None,        // not in the physics world (bullets, the hole)
    Static,      // never moves: walls, turrets
    Kinematic,   // moved by its actor's own Tick (sliding or spinning obstacles); pushes the ball, never pushed back
    Dynamic,     // moved by physics: the ball
};

// The shape of a body, in pixels, around the actor's position
struct CollisionShape
{
    enum class Kind { Circle, Box };

    Kind    kind = Kind::Circle;
    float   radius = 0.0f;          // for a circle
    Vector2 halfSize = { 0, 0 };    // for a box
};

// What an actor asks for: what kind of body, and what shape
struct Collision
{
    BodyType       type = BodyType::None;
    CollisionShape shape;
};

// What a ray touched first, if anything
struct RayHit
{
    bool    hit = false;
    BodyId  body = 0;
    Vector2 point = { 0, 0 };
};

// Collision layers. A body is on some layers (bits) and bounces off bodies on others.
// Two bodies bounce only if each one's layers are in the other's "bounces off" list.
// Physics gives the bits no meaning: gameplay decides what each one is for.
constexpr uint64_t DefaultLayer = 1;    // every body starts here (Box2D's default)
constexpr uint64_t AllLayers = ~0ull;   // every bit set

// Moves bodies and reports hits, using Box2D.
// Only files in physics/ include Box2D, and everything here is in pixels and radians (clockwise on screen).
class Physics
{
public:
    Physics();
    ~Physics();

    Physics(const Physics&) = delete;              // each Physics owns one Box2D world
    Physics& operator=(const Physics&) = delete;

    BodyId AddBody(BodyType type, const CollisionShape& shape, Vector2 position, float angle = 0.0f);
    void   RemoveBody(BodyId body);

    void MoveTo(BodyId kinematic, Vector2 position, float angle, float dt);   // arrives here at the end of the next step

    void    SetPosition(BodyId body, Vector2 position);
    void    SetVelocity(BodyId body, Vector2 velocity);   // pixels per second
    void    SetSpin(BodyId body, float radiansPerSecond);
    void SetLayers(BodyId body, uint64_t layers, uint64_t bouncesOff);
    Vector2 GetPosition(BodyId body) const;
    Vector2 GetVelocity(BodyId body) const;
    float   GetAngle(BodyId body) const;

    bool Step(float dt);   // advance by dt; true if a dynamic body (the ball) started touching something

    RayHit CastRay(Vector2 from, Vector2 to) const;   // the first body on the line from 'from' to 'to'

private:
    uint32_t m_world;   // the Box2D world, stored as a number so this header needs no Box2D
};