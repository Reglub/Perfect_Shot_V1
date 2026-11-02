#pragma once

#include <vector>
#include "raylib.h"

class Puck;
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
        Vector2 normal = { 0, 0 };   // Direction to push the puck out (length 1)
        float   depth = 0.0f;       // How far the puck has sunk in (overlap)
    };

    // Detection + overlap
    Contact PuckVsRect(const Puck& puck, Rectangle rect);
    Contact PuckVsCircle(const Puck& puck, Vector2 center, float radius);
    Contact PuckVsObstacle(const Puck& puck, const Obstacle& obstacle);
    Contact PuckVsScreenEdges(const Puck& puck);

    // Response: push the puck out of the overlap and reflect its velocity
    void Resolve(Puck& puck, const Contact& contact);

    // One frame: move the puck and bounce it off obstacles and screen edges.
    // Movement is split into small sub-steps so a fast puck can't skip
    // through a thin wall between frames.
    void Step(Puck& puck, const std::vector<Obstacle>& obstacles, float deltaTime);

    // bullets. Walls and bumpers stop them, and a bullet touching the puck destroys it.
    void StopBulletsAtObstacles(Bullets& bullets, const std::vector<Obstacle>& obstacles);
    bool BulletHitsPuck(Bullets& bullets, const Puck& puck);   // Also removes that bullet
}