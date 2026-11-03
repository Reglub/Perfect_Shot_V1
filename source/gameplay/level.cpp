#include "level.h"
#include "puck.h"

Level::Level(Vector2 startPosition, Rectangle startZone, Vector2 holeCenter, float holeRadius)
    : m_startPosition(startPosition), m_startZone(startZone),
    m_holeCenter(holeCenter), m_holeRadius(holeRadius)
{
}

void Level::UpdateTurrets(const Puck& puck)
{
    for (Turret& turret : m_turrets) turret.AimAt(puck.GetPosition());
}

void Level::SetTime(float seconds)
{
    // Each obstacle works out its own position and angle from the time
    for (Obstacle& obstacle : m_obstacles) obstacle.SetTime(seconds);
}

bool Level::IsTouchingHole(const Puck& puck) const
{
    return CheckCollisionCircles(puck.GetPosition(), puck.GetRadius(), m_holeCenter, m_holeRadius);
}

bool Level::IsInStartZone(const Puck& puck) const
{
    return CheckCollisionCircleRec(puck.GetPosition(), puck.GetRadius(), m_startZone);
}

void Level::Draw() const
{
    // Start zone: light fill with an outline
    DrawRectangleRec(m_startZone, Fade(SKYBLUE, 0.3f));
    DrawRectangleLinesEx(m_startZone, 2.0f, SKYBLUE);

    // Hole
    DrawCircleV(m_holeCenter, m_holeRadius, BLACK);
    DrawCircleLinesV(m_holeCenter, m_holeRadius + 3.0f, DARKGRAY);

    for (const Obstacle& obstacle : m_obstacles) obstacle.Draw();
    for (const Turret& turret : m_turrets)       turret.Draw();
}