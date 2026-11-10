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
    Contact CircleVsBox(Vector2 p, float r, Vector2 boxCenter, Vector2 half, float angle)
    {
        Contact c;
        const Vector2 local = Vector2Rotate(Vector2Subtract(p, boxCenter), -angle);
        const Vector2 closest = { Clamp(local.x, -half.x, half.x), Clamp(local.y, -half.y, half.y) };
        const Vector2 diff = Vector2Subtract(local, closest);
        const float dist = Vector2Length(diff);
        Vector2 normal;

        if (dist > 0.0f)
        {
            if (dist >= r) return c;
            normal = Vector2Scale(diff, 1.0f / dist);
            c.depth = r - dist;
        }
        else
        {
            const float toLeft = local.x + half.x;
            const float toRight = half.x - local.x;
            const float toTop = local.y + half.y;
            const float toBottom = half.y - local.y;
            const float nearest = std::min({ toLeft, toRight, toTop, toBottom });

            if (nearest == toLeft) { normal = { -1, 0 }; c.depth = toLeft + r; }
            else if (nearest == toRight) { normal = { 1, 0 }; c.depth = toRight + r; }
            else if (nearest == toTop) { normal = { 0, -1 }; c.depth = toTop + r; }
            else { normal = { 0, 1 }; c.depth = toBottom + r; }
        }

        c.hit = true;
        c.normal = Vector2Rotate(normal, angle);
        return c;
    }

    Contact CircleVsCircle(Vector2 p, float r, Vector2 center, float radius)
    {
        Contact c;
        const Vector2 diff = Vector2Subtract(p, center);
        const float dist = Vector2Length(diff);
        const float minDist = r + radius;
        if (dist >= minDist) return c;

        c.hit = true;
        c.depth = minDist - dist;
        c.normal = dist > 0.0f ? Vector2Scale(diff, 1.0f / dist) : Vector2{ 0, -1 };
        return c;
    }

    Contact CircleVsObstacle(Vector2 p, float r, const Obstacle& obstacle)
    {
        Contact c = obstacle.GetShape() == Obstacle::Shape::Rectangle
            ? CircleVsBox(p, r, obstacle.GetCenter(), obstacle.GetHalfSize(), obstacle.GetAngle())
            : CircleVsCircle(p, r, obstacle.GetCenter(), obstacle.GetRadius());

        if (c.hit)
        {
            const Vector2 point = Vector2Subtract(p, Vector2Scale(c.normal, r));
            c.surfaceVelocity = obstacle.GetVelocityAt(point);
        }
        return c;
    }

    Contact BallVsObstacle(const Ball& ball, const Obstacle& obstacle)
    {
        return CircleVsObstacle(ball.GetPosition(), ball.GetRadius(), obstacle);
    }

    Contact BallVsBounds(const Ball& ball, Rectangle bounds)
    {
        Contact c;
        const Vector2 p = ball.GetPosition();
        const float r = ball.GetRadius();
        auto consider = [&](float depth, Vector2 normal)
            {
                if (depth > 0.0f && depth > c.depth)
                {
                    c.hit = true;
                    c.depth = depth;
                    c.normal = normal;
                }
            };
        consider(bounds.x + r - p.x, Vector2{ 1, 0 });
        consider(p.x + r - (bounds.x + bounds.width), Vector2{ -1, 0 });
        consider(bounds.y + r - p.y, Vector2{ 0, 1 });
        consider(p.y + r - (bounds.y + bounds.height), Vector2{ 0, -1 });
        return c;
    }

    bool Resolve(Ball& ball, const Contact& contact)
    {
        if (!contact.hit) return false;

        ball.SetPosition(Vector2Add(ball.GetPosition(), Vector2Scale(contact.normal, contact.depth)));
        const Vector2 relativeVelocity = Vector2Subtract(ball.GetVelocity(), contact.surfaceVelocity);
        const float into = -Vector2DotProduct(relativeVelocity, contact.normal);
        if (into <= 0.0f) return false;

        ball.SetVelocity(Vector2Add(Vector2Reflect(relativeVelocity, contact.normal), contact.surfaceVelocity));

        const float radius = ball.GetRadius();
        if (radius > 0.0f)
        {
            const Vector2 tangent = { -contact.normal.y, contact.normal.x };
            const float spin = ball.GetAngularVelocity();
            const float slip = Vector2DotProduct(relativeVelocity, tangent) - spin * radius;
            const float maxChange = 4.0f * ImpactFriction * into / radius;
            const float change = Clamp(slip / radius, -maxChange, maxChange);
            ball.SetAngularVelocity(Clamp(spin + change, -MaxSpin, MaxSpin));
        }
        return true;
    }

    void ApplyFriction(Ball& ball, float friction, float deltaTime)
    {
        const Vector2 velocity = ball.GetVelocity();
        const float speed = Vector2Length(velocity);
        if (speed == 0.0f)
        {
            // A resting ball cannot keep spinning in place in this model.
            ball.SetAngularVelocity(0.0f);
            return;
        }
        if (friction <= 0.0f || deltaTime <= 0.0f) return;

        const float nextSpeed = std::max(0.0f, speed - friction * deltaTime);
        const float speedRatio = nextSpeed / speed;
        if (nextSpeed == 0.0f) ball.SetVelocity({ 0, 0 });
        else ball.SetVelocity(Vector2Scale(velocity, speedRatio));

        // Roll and spin slow together; the spin reaches zero on the same step as speed.
        ball.SetAngularVelocity(ball.GetAngularVelocity() * speedRatio);
    }

    bool Step(Ball& ball, Level& level, float time, float deltaTime)
    {
        const float distance = Vector2Length(ball.GetVelocity()) * deltaTime;
        const float maxMove = std::max(1.0f, ball.GetRadius() * 0.5f);
        const int subSteps = std::max(1, static_cast<int>(std::ceil(distance / maxMove)));
        const float subDelta = deltaTime / subSteps;
        bool collided = false;

        for (int i = 0; i < subSteps; ++i)
        {
            level.SetTime(time + subDelta * (i + 1));
            const float friction = GetSurfaceInfo(level.SurfaceAt(ball.GetPosition())).friction;
            ApplyFriction(ball, friction, subDelta);
            ball.Move(subDelta);
            for (const Obstacle& obstacle : level.GetObstacles())
                collided = Resolve(ball, BallVsObstacle(ball, obstacle)) || collided;
            collided = Resolve(ball, BallVsBounds(ball, level.GetBounds())) || collided;
            collided = Resolve(ball, BallVsBounds(ball, level.GetBounds())) || collided;
        }
        return collided;
    }

    void StopBulletsAtObstacles(Bullets& bullets, const std::vector<Obstacle>& obstacles)
    {
        const float r = bullets.GetRadius();
        for (Bullets::Bullet& bullet : bullets.GetBullets())
        {
            if (!bullet.active) continue;
            for (const Obstacle& obstacle : obstacles)
            {
                if (CircleVsObstacle(bullet.position, r, obstacle).hit)
                {
                    bullet.active = false;
                    break;
                }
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
}