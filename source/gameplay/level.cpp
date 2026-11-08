#include "level.h"
#include "ball.h"

Level::Level(Vector2 startPosition, Rectangle startZone, Vector2 holeCenter, float holeRadius)
    : m_startPosition(startPosition), m_startZone(startZone),
    m_holeCenter(holeCenter), m_holeRadius(holeRadius)
{
}

void Level::UpdateTurrets(const Ball& ball)
{
    for (Turret& turret : m_turrets) turret.AimAt(ball.GetPosition());
}

bool Level::IsTouchingHole(const Ball& ball) const
{
    return CheckCollisionCircles(ball.GetPosition(), ball.GetRadius(), m_holeCenter, m_holeRadius);
}

bool Level::IsInStartZone(const Ball& ball) const
{
    return CheckCollisionCircleRec(ball.GetPosition(), ball.GetRadius(), m_startZone);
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