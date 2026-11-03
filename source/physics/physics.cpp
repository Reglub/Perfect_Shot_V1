#include "physics.h"
#include "gameplay/puck.h"
#include "gameplay/obstacle.h"
#include "gameplay/level.h"
#include "gameplay/bullet.h"

#include "raymath.h"   // Vector2 maths that ships with raylib

#include <algorithm>
#include <cmath>

namespace Physics
{

    //------------------------------------------------------------------------------------
    // Detection + overlap
    //------------------------------------------------------------------------------------

    // Circle vs a rectangle.
    Contact CircleVsBox(Vector2 p, float r, Vector2 boxCenter, Vector2 half, float angle)
    {
        Contact c;
        // Rotate the circle backwards so we can treat the box as not rotated
        const Vector2 local = Vector2Rotate(Vector2Subtract(p, boxCenter), -angle);

        // Closest point on the box to the circle's centre
        const Vector2 closest = { Clamp(local.x, -half.x, half.x), Clamp(local.y, -half.y, half.y) };
        const Vector2 diff = Vector2Subtract(local, closest);
        const float   dist = Vector2Length(diff);

        Vector2 normal;
        if (dist > 0.0f)
        {
            // Centre is outside the rectangle: push out away from the closest point
            if (dist >= r) return c;   // Not touching
            normal = Vector2Scale(diff, 1.0f / dist);
            c.depth = r - dist;
        }
        else
        {
            // Centre is inside the box (deep overlap): push out the nearest side
            const float toLeft = local.x + half.x;
            const float toRight = half.x - local.x;
            const float toTop = local.y + half.y;
            const float toBottom = half.y - local.y;
            const float nearest = std::min({ toLeft, toRight, toTop, toBottom });

            if (nearest == toLeft) { normal = { -1, 0 }; c.depth = toLeft + r; }
            else if (nearest == toRight) { normal = { 1, 0 }; c.depth = toRight + r; }
            else if (nearest == toTop) { normal = { 0, -1 }; c.depth = toTop + r; }
            else { normal = { 0,  1 }; c.depth = toBottom + r; }
        }

        c.hit = true;
        c.normal = Vector2Rotate(normal, angle);   // Rotate the direction back to match the box
        return c;
    }

    Contact CircleVsCircle(Vector2 p, float r, Vector2 center, float radius)
    {
        Contact c;
        const Vector2 diff = Vector2Subtract(p, center);
        const float   dist = Vector2Length(diff);
        const float   minDist = r + radius;

        if (dist >= minDist) return c;   // Not touching

        c.hit = true;
        c.depth = minDist - dist;
        // If the centres are exactly on top of each other, pick any direction
        c.normal = (dist > 0.0f) ? Vector2Scale(diff, 1.0f / dist) : Vector2{ 0, -1 };
        return c;
    }

    Contact CircleVsObstacle(Vector2 p, float r, const Obstacle& obstacle)
    {
        Contact c = (obstacle.GetShape() == Obstacle::Shape::Rectangle)
            ? CircleVsBox(p, r, obstacle.GetCenter(), obstacle.GetHalfSize(), obstacle.GetAngle())
            : CircleVsCircle(p, r, obstacle.GetCenter(), obstacle.GetRadius());

        // Save how fast the obstacle is moving where the circle touches it
        if (c.hit) c.surfaceVelocity = obstacle.GetVelocityAt(Vector2Subtract(p, Vector2Scale(c.normal, r)));
        return c;
    }

    Contact PuckVsObstacle(const Puck& puck, const Obstacle& obstacle)
    {
        return CircleVsObstacle(puck.GetPosition(), puck.GetRadius(), obstacle);
    }

    Contact PuckVsScreenEdges(const Puck& puck)
    {
        Contact c;
        const Vector2 p = puck.GetPosition();
        const float   r = puck.GetRadius();
        const float   w = (float)GetScreenWidth();
        const float   h = (float)GetScreenHeight();

        // Report the deepest edge overlap (corners get handled over two checks)
        auto consider = [&](float depth, Vector2 normal)
            {
                if (depth > 0.0f && depth > c.depth) { c.hit = true; c.depth = depth; c.normal = normal; }
            };
        consider(r - p.x, Vector2{ 1,  0 });   // Left edge
        consider(p.x + r - w, Vector2{ -1,  0 });   // Right edge
        consider(r - p.y, Vector2{ 0,  1 });   // Top edge
        consider(p.y + r - h, Vector2{ 0, -1 });   // Bottom edge
        return c;
    }

    //------------------------------------------------------------------------------------
    // Response
    //------------------------------------------------------------------------------------
    void Resolve(Puck& puck, const Contact& contact)
    {
        if (!contact.hit) return;

        // 1. Push out of the overlap
        puck.SetPosition(Vector2Add(puck.GetPosition(), Vector2Scale(contact.normal, contact.depth)));

        // Puck speed compared to the obstacle, so moving obstacles push the puck
        const Vector2 v = Vector2Subtract(puck.GetVelocity(), contact.surfaceVelocity);

        // How fast the puck is going into the surface. If it's already moving away, don't bounce
        const float into = -Vector2DotProduct(v, contact.normal);
        if (into <= 0.0f) return;

        // 2. Bounce off the surface without losing speed
        puck.SetVelocity(Vector2Add(Vector2Reflect(v, contact.normal), contact.surfaceVelocity));

        // 3. Spin: rubbing against the surface makes the puck spin.
        //    Harder hits can change the spin more, light touches only a little.
        const Vector2 along = { -contact.normal.y, contact.normal.x };   // Direction along the surface
        const float   r = puck.GetRadius();
        const float   spin = puck.GetAngularVelocity();
        const float   slip = Vector2DotProduct(v, along) - spin * r;    // How fast the edge slides on the surface
        const float   maxChange = 4.0f * Friction * into / r;          // Biggest spin change one hit can make
        const float   change = Clamp(slip / r, -maxChange, maxChange);
        puck.SetAngularVelocity(Clamp(spin + change, -MaxSpin, MaxSpin));
    }

    //------------------------------------------------------------------------------------
    // One frame
    //------------------------------------------------------------------------------------
    void Step(Puck& puck, Level& level, float time, float deltaTime)
    {
        // Split the frame so the puck moves at most half its radius per sub-step
        const float distance = Vector2Length(puck.GetVelocity()) * deltaTime;
        const float maxMove = puck.GetRadius() * 0.5f;
        const int   subSteps = std::max(1, (int)std::ceil(distance / maxMove));
        const float subDelta = deltaTime / subSteps;

        for (int i = 0; i < subSteps; i++)
        {
            level.SetTime(time + subDelta * (i + 1));   // Move the obstacles a bit each step too
            puck.Move(subDelta);

            for (const Obstacle& obstacle : level.GetObstacles())
                Resolve(puck, PuckVsObstacle(puck, obstacle));

            // Two edge checks so a corner (touching two edges) is fully handled
            Resolve(puck, PuckVsScreenEdges(puck));
            Resolve(puck, PuckVsScreenEdges(puck));
        }
    }

    //------------------------------------------------------------------------------------
    // Bullets
    //------------------------------------------------------------------------------------

    void StopBulletsAtObstacles(Bullets& bullets, const std::vector<Obstacle>& obstacles)
    {
        const float r = bullets.GetRadius();

        for (Bullets::Bullet& b : bullets.GetBullets())
        {
            if (!b.active) continue;

            for (const Obstacle& obstacle : obstacles)
            {
                // Uses the puck's check so rotated walls also stop bullets
                if (CircleVsObstacle(b.position, r, obstacle).hit) { b.active = false; break; }
            }
        }
    }

    bool BulletHitsPuck(Bullets& bullets, const Puck& puck)
    {
        for (Bullets::Bullet& b : bullets.GetBullets())
        {
            if (b.active && CheckCollisionCircles(b.position, bullets.GetRadius(),
                puck.GetPosition(), puck.GetRadius()))
            {
                b.active = false;
                return true;
            }
        }
        return false;
    }

} // namespace Physics
