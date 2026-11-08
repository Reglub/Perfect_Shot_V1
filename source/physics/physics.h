#pragma once

#include <vector>
#include "raylib.h"

class Ball;
class Obstacle;
class Bullets;

// All collision detection, overlap and response for the game.
// Rules (from the design): no friction, perfectly bouncy walls -> no speed is ever lost.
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
    Contact BallVsScreenEdges(const Ball& ball);

    // Response: push the ball out of the overlap and reflect its velocity
    void Resolve(Ball& ball, const Contact& contact);

    // One frame: move the ball and bounce it off obstacles and screen edges.
    // Movement is split into small sub-steps so a fast ball can't skip
    // through a thin wall between frames.
    void Step(Ball& ball, const std::vector<Obstacle>& obstacles, float deltaTime);

    // bullets. Walls and bumpers stop them, and a bullet touching the ball destroys it.
    void StopBulletsAtObstacles(Bullets& bullets, const std::vector<Obstacle>& obstacles);
    bool BulletHitsBall(Bullets& bullets, const Ball& ball);   // Also removes that bullet
}