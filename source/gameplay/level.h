#pragma once

#include <vector>
#include "raylib.h"
#include "actors/obstacle.h"
#include "actors/turret.h"
#include "surface.h"

class Ball;

// One level's layout: its size, the ground (a default surface plus zones of
// other surfaces), the tee, the hole, and everything placed in between.
// The ball and shot are owned by gameplay, not the level, since they change every shot.

class Level
{
public:
    Level(Vector2 teePosition, Vector2 holeCenter, float holeRadius,
        Vector2 size = Vector2{ 1600, 900 }, Surface defaultSurface = Surface::Felt);

    // obstacle
    void AddObstacle(const Obstacle& obstacle) { m_obstacles.push_back(obstacle); }
    
    // turret
    void AddTurret(const Turret& turret) { m_turrets.push_back(turret); }

    // Surface zones are laid on top of the default surface. Where zones overlap,
    // the one added LAST wins (it's drawn on top, and it's what the ball feels).
    void AddSurfaceRect(Rectangle area, Surface surface);
    void AddSurfaceCircle(Vector2 center, float radius, Surface surface);

    // Turrets aim at the ball
    void UpdateTurrets(const Ball& ball);
    void SetTime(float seconds);
    void Draw() const;

    // What's under a point (the ball checks its centre)
    Surface SurfaceAt(Vector2 position) const;

    // Rule checks (from shapes_collision_area: yes/no overlap tests)
    bool IsTouchingHole(const Ball& ball) const;     // Win

    Vector2 GetTeePosition() const { return m_teePosition; }
    Rectangle GetBounds() const { return Rectangle{ 0, 0, m_size.x, m_size.y }; }
    const std::vector<Obstacle>& GetObstacles() const { return m_obstacles; }
    const std::vector<Turret>& GetTurrets() const { return m_turrets; }

private:
    
    // A patch of a different surface: a rectangle or a circle
    struct SurfaceZone
    {
        bool      isCircle;
        Rectangle area;      // Used when isCircle is false
        Vector2   center;    // Used when isCircle is true
        float     radius;    // Used when isCircle is true
        Surface   surface;
    };

    Vector2   m_teePosition;
    Vector2   m_holeCenter;
    float     m_holeRadius;
    Vector2   m_size;
    Surface   m_defaultSurface;

    std::vector<SurfaceZone> m_zones;
    std::vector<Obstacle> m_obstacles;
    std::vector<Turret>   m_turrets;
};
