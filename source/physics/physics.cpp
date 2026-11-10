#include "physics.h"
#include "gameplay/ball.h"
#include "gameplay/obstacle.h"
#include "gameplay/bullet.h"
#include "gameplay/level.h"
#include "gameplay/surface.h" 

#include "raymath.h"   // Vector2 maths that ships with raylib

#include <algorithm>
#include <cmath>

namespace Physics
{

    //------------------------------------------------------------------------------------
    // Detection + overlap
    //------------------------------------------------------------------------------------
    Contact BallVsRect(const Ball& ball, Rectangle rect)
    {
        Contact c;
        const Vector2 p = ball.GetPosition();
        const float   r = ball.GetRadius();

        // Closest point on the rectangle to the ball's centre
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

    Contact BallVsCircle(const Ball& ball, Vector2 center, float radius)
    {
        Contact c;
        const Vector2 diff = Vector2Subtract(ball.GetPosition(), center);
        const float   dist = Vector2Length(diff);
        const float   minDist = ball.GetRadius() + radius;

        if (dist >= minDist) return c;   // Not touching

        c.hit = true;
        c.depth = minDist - dist;
        // If the centres are exactly on top of each other, pick any direction
        c.normal = (dist > 0.0f) ? Vector2Scale(diff, 1.0f / dist) : Vector2{ 0, -1 };
        return c;
    }

    Contact BallVsObstacle(const Ball& ball, const Obstacle& obstacle)
    {
        switch (obstacle.GetShape())
        {
        case Obstacle::Shape::Rectangle: return BallVsRect(ball, obstacle.GetRect());
        case Obstacle::Shape::Circle:    return BallVsCircle(ball, obstacle.GetCenter(), obstacle.GetRadius());
        }
        return Contact{};
    }

    // levels can be bigger than the window
    Contact BallVsBounds(const Ball& ball, Rectangle bounds)
    {
        Contact c;
        const Vector2 p = ball.GetPosition();
        const float   r = ball.GetRadius();
        const float   left = bounds.x;
        const float   top = bounds.y;
        const float   right = bounds.x + bounds.width;
        const float   bottom = bounds.y + bounds.height;

        // Report the deepest edge overlap (corners get handled over two checks)
        auto consider = [&](float depth, Vector2 normal)
            {
                if (depth > 0.0f && depth > c.depth) { c.hit = true; c.depth = depth; c.normal = normal; }
            };
        consider(left + r - p.x, Vector2{ 1,  0 });   // Left edge
        consider(p.x + r - right, Vector2{ -1,  0 });   // Right edge
        consider(top + r - p.y, Vector2{ 0,  1 });   // Top edge
        consider(p.y + r - bottom, Vector2{ 0, -1 });   // Bottom edge
        return c;
    }

    //------------------------------------------------------------------------------------
    // Response
    //------------------------------------------------------------------------------------
    bool Resolve(Ball& ball, const Contact& contact)   // changed from void to bool to see if it bounced off of a surface
    {
        if (!contact.hit) return false;

        // 1. Push out of the overlap
        ball.SetPosition(Vector2Add(ball.GetPosition(), Vector2Scale(contact.normal, contact.depth)));

        // 2. Bounce, but only if moving into the surface (otherwise it's already
        //    leaving and we'd flip it back in). Reflecting keeps the same speed.
        const Vector2 v = ball.GetVelocity();
        if (Vector2DotProduct(v, contact.normal) < 0.0f)
        {
            ball.SetVelocity(Vector2Reflect(v, contact.normal));
            return true;
        }
        return false;
    }

    //------------------------------------------------------------------------------------
    // Friction
    //------------------------------------------------------------------------------------
    void ApplyFriction(Ball& ball, float friction, float deltaTime)
    {
        const Vector2 v = ball.GetVelocity();
        const float   speed = Vector2Length(v);
        const float   loss = friction * deltaTime;   // Speed lost during this step

        // Losing more speed than it has = the ball stops (instead of going backwards)
        if (speed <= loss) { ball.Stop(); return; }

        // Same direction, less speed: scale the velocity down by (new speed / old speed)
        ball.SetVelocity(Vector2Scale(v, (speed - loss) / speed));
    }

    //------------------------------------------------------------------------------------
    // One step
    //------------------------------------------------------------------------------------
    bool Step(Ball& ball, const Level& level, float deltaTime)   //changed from void to bool to check if it bounced off of anything in this step
    {
        bool bounced = false;
        // Split the frame so the ball moves at most half its radius per sub-step
        const float distance = Vector2Length(ball.GetVelocity()) * deltaTime;
        const float maxMove = ball.GetRadius() * 0.5f;
        const int   subSteps = std::max(1, (int)std::ceil(distance / maxMove));
        const float subDelta = deltaTime / subSteps;

        for (int i = 0; i < subSteps; i++)
        {
            ball.Move(subDelta);

            // slow down by the friction of whatever surface the ball's centre is on
            const Surface under = level.SurfaceAt(ball.GetPosition());
            ApplyFriction(ball, GetSurfaceInfo(under).friction, subDelta);

            for (const Obstacle& obstacle : level.GetObstacles())   // from the level
                if (Resolve(ball, BallVsObstacle(ball, obstacle))) bounced = true;

            // Two edge checks so a corner (touching two edges) is fully handled
            const Rectangle bounds = level.GetBounds();
            if (Resolve(ball, BallVsBounds(ball, bounds))) bounced = true;
            if (Resolve(ball, BallVsBounds(ball, bounds))) bounced = true;
        }

        return bounced;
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

    bool BulletHitsBall(Bullets& bullets, const Ball& ball)
    {
        for (Bullets::Bullet& b : bullets.GetBullets())
        {
            if (b.active && CheckCollisionCircles(b.position, bullets.GetRadius(),
                ball.GetPosition(), ball.GetRadius()))
            {
                b.active = false;
                return true;
            }
        }
        return false;
    }

} // namespace Physics