#include "physics.h"
#include "gameplay/puck.h"
#include "gameplay/obstacle.h"
#include "gameplay/bullet.h"

#include "raymath.h"   // Vector2 maths that ships with raylib

#include <algorithm>
#include <cmath>

namespace Physics
{

    //------------------------------------------------------------------------------------
    // Detection + overlap
    //------------------------------------------------------------------------------------
    Contact PuckVsRect(const Puck& puck, Rectangle rect)
    {
        Contact c;
        const Vector2 p = puck.GetPosition();
        const float   r = puck.GetRadius();

        // Closest point on the rectangle to the puck's centre
        const Vector2 closest = {
            Clamp(p.x, rect.x, rect.x + rect.width),
            Clamp(p.y, rect.y, rect.y + rect.height)
        };

        const Vector2 diff = Vector2Subtract(p, closest);
        const float   dist = Vector2Length(diff);

        if (dist > 0.0f)
        {
            // Centre is outside the rectangle: push out away from the closest point
            if (dist >= r) return c;   // Not touching
            c.hit = true;
            c.normal = Vector2Scale(diff, 1.0f / dist);
            c.depth = r - dist;
            return c;
        }

        // Centre is inside the rectangle (deep overlap): push out the nearest side
        const float toLeft = p.x - rect.x;
        const float toRight = rect.x + rect.width - p.x;
        const float toTop = p.y - rect.y;
        const float toBottom = rect.y + rect.height - p.y;
        const float nearest = std::min({ toLeft, toRight, toTop, toBottom });

        c.hit = true;
        if (nearest == toLeft) { c.normal = { -1, 0 }; c.depth = toLeft + r; }
        else if (nearest == toRight) { c.normal = { 1, 0 }; c.depth = toRight + r; }
        else if (nearest == toTop) { c.normal = { 0, -1 }; c.depth = toTop + r; }
        else { c.normal = { 0,  1 }; c.depth = toBottom + r; }
        return c;
    }

    Contact PuckVsCircle(const Puck& puck, Vector2 center, float radius)
    {
        Contact c;
        const Vector2 diff = Vector2Subtract(puck.GetPosition(), center);
        const float   dist = Vector2Length(diff);
        const float   minDist = puck.GetRadius() + radius;

        if (dist >= minDist) return c;   // Not touching

        c.hit = true;
        c.depth = minDist - dist;
        // If the centres are exactly on top of each other, pick any direction
        c.normal = (dist > 0.0f) ? Vector2Scale(diff, 1.0f / dist) : Vector2{ 0, -1 };
        return c;
    }

    Contact PuckVsObstacle(const Puck& puck, const Obstacle& obstacle)
    {
        switch (obstacle.GetShape())
        {
        case Obstacle::Shape::Rectangle: return PuckVsRect(puck, obstacle.GetRect());
        case Obstacle::Shape::Circle:    return PuckVsCircle(puck, obstacle.GetCenter(), obstacle.GetRadius());
        }
        return Contact{};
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

        // 2. Bounce, but only if moving into the surface (otherwise it's already
        //    leaving and we'd flip it back in). Reflecting keeps the same speed.
        const Vector2 v = puck.GetVelocity();
        if (Vector2DotProduct(v, contact.normal) < 0.0f)
            puck.SetVelocity(Vector2Reflect(v, contact.normal));
    }

    //------------------------------------------------------------------------------------
    // One frame
    //------------------------------------------------------------------------------------
    void Step(Puck& puck, const std::vector<Obstacle>& obstacles, float deltaTime)
    {
        // Split the frame so the puck moves at most half its radius per sub-step
        const float distance = Vector2Length(puck.GetVelocity()) * deltaTime;
        const float maxMove = puck.GetRadius() * 0.5f;
        const int   subSteps = std::max(1, (int)std::ceil(distance / maxMove));
        const float subDelta = deltaTime / subSteps;

        for (int i = 0; i < subSteps; i++)
        {
            puck.Move(subDelta);

            for (const Obstacle& obstacle : obstacles)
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
                // From shapes_collision_area: raylib's yes/no overlap checks
                const bool hit = (obstacle.GetShape() == Obstacle::Shape::Rectangle)
                    ? CheckCollisionCircleRec(b.position, r, obstacle.GetRect())
                    : CheckCollisionCircles(b.position, r, obstacle.GetCenter(), obstacle.GetRadius());

                if (hit) { b.active = false; break; }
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