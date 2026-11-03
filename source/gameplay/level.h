#pragma once

#include <vector>
#include "raylib.h"
#include "obstacle.h"
#include "turret.h"

class Puck;

// One level's layout: where the puck starts, the start zone, the hole,
// and everything placed in between. The puck and shot are owned by gameplay,
// not the level, since they change every attempt.
class Level
{
public:
    Level(Vector2 startPosition, Rectangle startZone, Vector2 holeCenter, float holeRadius);

    void AddObstacle(const Obstacle& obstacle) { m_obstacles.push_back(obstacle); }
    void AddTurret(const Turret& turret) { m_turrets.push_back(turret); }

    void UpdateTurrets(const Puck& puck);   // Turrets aim at the puck
    void SetTime(float seconds);            // Moves the obstacles to where they are at this time
    void Draw() const;

    // Rule checks (from shapes_collision_area: yes/no overlap tests)
    bool IsTouchingHole(const Puck& puck) const;     // Win
    bool IsInStartZone(const Puck& puck) const;      // Used for "came back to start" rule

    Vector2 GetStartPosition() const { return m_startPosition; }
    const std::vector<Obstacle>& GetObstacles() const { return m_obstacles; }
    const std::vector<Turret>& GetTurrets() const { return m_turrets; }

private:
    Vector2   m_startPosition;
    Rectangle m_startZone;
    Vector2   m_holeCenter;
    float     m_holeRadius;

    std::vector<Obstacle> m_obstacles;
    std::vector<Turret>   m_turrets;
};
