#pragma once

#include <vector>
#include "raylib.h"

class Puck;
class Obstacle;
class Level;
class Bullets;

// All collision detection, overlap and response for the game.
// Rules (from the design): no friction, perfectly bouncy walls -> no speed is ever lost.
namespace Physics
{
    // Result of a detection check.
    struct Contact
    {
        bool    hit = false;
        Vector2 normal = { 0, 0 };            // Direction to push the puck out (length 1)
        float   depth = 0.0f;                 // How far the puck has sunk in (overlap)
        Vector2 surfaceVelocity = { 0, 0 };   // How fast the thing it hit is moving there
    };

    // Detection + overlap (any circle, so bullets can use them against moving objects)
    Contact CircleVsBox(Vector2 center, float radius, Vector2 boxCenter, Vector2 halfSize, float angle);
    Contact CircleVsCircle(Vector2 center, float radius, Vector2 otherCenter, float otherRadius);
    Contact CircleVsObstacle(Vector2 center, float radius, const Obstacle& obstacle);
    Contact PuckVsObstacle(const Puck& puck, const Obstacle& obstacle);
    Contact PuckVsScreenEdges(const Puck& puck);

    // Friction: how grippy surfaces are
    // MaxSpin:  radians per second
    // Keeping the spin only visual for the circle to make the game easier
    constexpr float Friction = 0.2f;
    constexpr float MaxSpin = 25.0f;

    // Response: push the puck out of the overlap, bounce it and change its spin
    void Resolve(Puck& puck, const Contact& contact);

    // One frame: move the puck and obstacles, and bounce the puck off obstacles and screen edges.
    // Movement is split into small sub-steps so a fast puck can't skip
    // through a thin wall between frames.
    // time = seconds since the shot at the start of this frame (moves the obstacles)
    void Step(Puck& puck, Level& level, float time, float deltaTime);

    // bullets. Walls and bumpers stop them, and a bullet touching the puck destroys it.
    void StopBulletsAtObstacles(Bullets& bullets, const std::vector<Obstacle>& obstacles);
    bool BulletHitsPuck(Bullets& bullets, const Puck& puck);   // Also removes that bullet
}