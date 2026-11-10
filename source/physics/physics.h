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
    // Result of a detection check.
    struct Contact
    {
        bool    hit = false;
        Vector2 normal = { 0, 0 };   // Direction to push the ball out (length 1)
        float   depth = 0.0f;       // How far the ball has sunk in (overlap)
    };

    // Detection + overlap
    Contact BallVsRect(const Ball& ball, Rectangle rect);
    Contact BallVsCircle(const Ball& ball, Vector2 center, float radius);
    Contact BallVsObstacle(const Ball& ball, const Obstacle& obstacle);

    // level edge
    Contact BallVsBounds(const Ball& ball, Rectangle bounds);

    // Response: push the ball out of the overlap and reflect its velocity
    bool Resolve(Ball& ball, const Contact& contact); // same change as in physics.cpp

    // slow the ball by 'friction' (pixels/second per second) for 'deltaTime' seconds.
    // The ball keeps its direction; when its speed would drop below zero it stops.
    void ApplyFriction(Ball& ball, float friction, float deltaTime);

    // One step: move the ball, apply the friction of the surface under it, and bounce it
    // off obstacles and the level's edges. Movement is split into small sub-steps so a
    // fast ball can't skip through a thin wall.
    bool Step(Ball& ball, const Level& level, float deltaTime);  // same changes as in physics.cpp

    // bullets. Walls and bumpers stop them, and a bullet touching the ball destroys it.
    void StopBulletsAtObstacles(Bullets& bullets, const std::vector<Obstacle>& obstacles);
    bool BulletHitsBall(Bullets& bullets, const Ball& ball);   // Also removes that bullet
}