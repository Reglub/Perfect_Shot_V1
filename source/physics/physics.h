#pragma once

#include <vector>
#include "raylib.h"

// forward declarations for faster build times (these classes are used in function parameters, but not needed for the header)
class Ball;
class Obstacle;
class Bullets;
class Level;

// All collision detection, overlap and response for the game, plus surface friction.
// Walls are perfectly bouncy (no speed lost on a bounce); the SURFACE slows the ball
// as it rolls, by that surface's friction (see surface.h).
namespace Physics
{
    // Contact geometry and the velocity of a moving/rotating obstacle at the hit point.
    struct Contact
    {
        bool    hit = false;
        Vector2 normal = { 0, 0 };   // Direction to push the ball out (length 1)
        float   depth = 0.0f;       // How far the ball has sunk in (overlap)
        Vector2 surfaceVelocity = { 0, 0 };
    };

    // Detection + overlap
    Contact CircleVsBox(Vector2 center, float radius, Vector2 boxCenter, Vector2 halfSize, float angle);
    Contact CircleVsCircle(Vector2 center, float radius, Vector2 otherCenter, float otherRadius);
    Contact CircleVsObstacle(Vector2 center, float radius, const Obstacle& obstacle);
    Contact BallVsObstacle(const Ball& ball, const Obstacle& obstacle);

    // level edge
    Contact BallVsBounds(const Ball& ball, Rectangle bounds);

    // Response: push the ball out of the overlap and reflect its velocity
    bool Resolve(Ball& ball, const Contact& contact); // same change as in physics.cpp

    // Spin limits for bounces.
    // The ball keeps its direction; when its speed would drop below zero it stops.
    constexpr float MaxSpin = 25.0f;
    constexpr float ImpactFriction = 0.2f;

    // Reduce speed by friction * deltaTime without changing direction.
    void ApplyFriction(Ball& ball, float friction, float deltaTime);

    // One step: move the ball and obstacles to their position at 'time', then moves the ball.
    // Split into sub-steps so a fast ball can't skip through a thin wall,
    // and the obstacles move a little each sub-step.
    bool Step(Ball& ball, Level& level, float time, float deltaTime);

    // bullets. Walls and bumpers stop them, and a bullet touching the ball destroys it.
    void StopBulletsAtObstacles(Bullets& bullets, const std::vector<Obstacle>& obstacles);
    bool BulletHitsBall(Bullets& bullets, const Ball& ball);   // Also removes that bullet
}