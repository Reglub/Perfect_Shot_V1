#include "physics/physics.h"

#include <box2d/box2d.h>

namespace
{
    // Box2D is tuned for objects from 0.1 to 10 metres. With 50 pixels to a metre,
    // the ball (20 px) is 0.4 m and a level (1600 px) is 32 m.
    // Box2D is told this scale once, so everything we pass in stays in pixels.
    constexpr float PixelsPerMetre = 50.0f;

    constexpr float Bounciness = 1.0f;   // walls give back all the speed (the ground's friction slows the ball instead)
    constexpr float Grip = 0.5f;         // how hard walls grab the ball: turns glancing hits into spin, and side spin into a bent rebound
    constexpr float SpinFade = 0.5f;     // how quickly side spin dies away on the ground
    constexpr int   SubSteps = 4;        // Box2D's own smaller steps inside each step

    b2Vec2   ToB2(Vector2 v) { return b2Vec2{ v.x, v.y }; }
    Vector2  FromB2(b2Vec2 v) { return Vector2{ v.x, v.y }; }
    b2BodyId Body(BodyId id) { return b2LoadBodyId(id); }

    b2BodyType ToB2(BodyType type)
    {
        switch (type)
        {
        case BodyType::Kinematic: return b2_kinematicBody;
        case BodyType::Dynamic:   return b2_dynamicBody;
        default:                  return b2_staticBody;
        }
    }
}

Physics::Physics()
{
    b2SetLengthUnitsPerMeter(PixelsPerMetre);   // must come before the world is made

    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = b2Vec2{ 0, 0 };          // top-down: nothing falls
    m_world = b2StoreWorldId(b2CreateWorld(&worldDef));
}

Physics::~Physics()
{
    b2DestroyWorld(b2LoadWorldId(m_world));
}

//------------------------------------------------------------------------------------
// Bodies
//------------------------------------------------------------------------------------
BodyId Physics::AddBody(BodyType type, const CollisionShape& shape, Vector2 position, float angle)
{
    if (type == BodyType::None) return 0;
    const bool dynamic = (type == BodyType::Dynamic);

    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = ToB2(type);
    bodyDef.position = ToB2(position);
    bodyDef.rotation = b2MakeRot(angle);
    if (dynamic)
    {
        bodyDef.isBullet = true;           // checks its whole path each step, so it can't skip through thin walls
        bodyDef.enableSleep = false;       // the game decides when the ball has stopped
        bodyDef.angularDamping = SpinFade;
    }
    const b2BodyId body = b2CreateBody(b2LoadWorldId(m_world), &bodyDef);

    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.material.restitution = Bounciness;
    shapeDef.material.friction = Grip;
    shapeDef.enableContactEvents = dynamic;   // only the ball reports touches (for the knock sound)

    if (shape.kind == CollisionShape::Kind::Circle)
    {
        const b2Circle circle = { b2Vec2{ 0, 0 }, shape.radius };
        b2CreateCircleShape(body, &shapeDef, &circle);
    }
    else
    {
        const b2Polygon box = b2MakeBox(shape.halfSize.x, shape.halfSize.y);
        b2CreatePolygonShape(body, &shapeDef, &box);
    }
    return b2StoreBodyId(body);
}

void Physics::RemoveBody(BodyId body)
{
    if (body != 0) b2DestroyBody(Body(body));
}

// Box2D works out the speed and spin that bring the body here by the end of the next step.
// Moving it by speed (instead of teleporting it) is what lets it push the ball properly.
void Physics::MoveTo(BodyId kinematic, Vector2 position, float angle, float dt)
{
    b2Body_SetTargetTransform(Body(kinematic), b2Transform{ ToB2(position), b2MakeRot(angle) }, dt);
}

void Physics::SetPosition(BodyId body, Vector2 position)
{
    b2Body_SetTransform(Body(body), ToB2(position), b2Body_GetRotation(Body(body)));
}

void    Physics::SetVelocity(BodyId body, Vector2 velocity) { b2Body_SetLinearVelocity(Body(body), ToB2(velocity)); }
void    Physics::SetSpin(BodyId body, float radiansPerSecond) { b2Body_SetAngularVelocity(Body(body), radiansPerSecond); }

// Every body we make has exactly one shape, so the filter goes on that shape
void Physics::SetLayers(BodyId body, uint64_t layers, uint64_t bouncesOff)
{
    b2ShapeId shape;
    if (b2Body_GetShapes(Body(body), &shape, 1) != 1) return;

    b2Filter filter = b2Shape_GetFilter(shape);
    filter.categoryBits = layers;
    filter.maskBits = bouncesOff;
    b2Shape_SetFilter(shape, filter);
}

Vector2 Physics::GetPosition(BodyId body) const { return FromB2(b2Body_GetPosition(Body(body))); }
Vector2 Physics::GetVelocity(BodyId body) const { return FromB2(b2Body_GetLinearVelocity(Body(body))); }
float   Physics::GetAngle(BodyId body) const { return b2Rot_GetAngle(b2Body_GetRotation(Body(body))); }

//------------------------------------------------------------------------------------
// Step and queries
//------------------------------------------------------------------------------------
bool Physics::Step(float dt)
{
    const b2WorldId world = b2LoadWorldId(m_world);
    b2World_Step(world, dt, SubSteps);
    return b2World_GetContactEvents(world).beginCount > 0;
}

RayHit Physics::CastRay(Vector2 from, Vector2 to) const
{
    const b2Vec2 start = ToB2(from);
    const b2Vec2 path = b2Sub(ToB2(to), start);
    const b2RayResult result = b2World_CastRayClosest(b2LoadWorldId(m_world), start, path, b2DefaultQueryFilter());

    RayHit hit;
    if (result.hit)
    {
        hit.hit = true;
        hit.body = b2StoreBodyId(b2Shape_GetBody(result.shapeId));
        hit.point = FromB2(result.point);
    }
    return hit;
}