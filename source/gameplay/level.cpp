#include "level.h"
#include "actors/ball.h"

Level::Level(Vector2 teePosition, Vector2 holeCenter, float holeRadius, Vector2 size, Surface defaultSurface)
    : m_teePosition(teePosition), m_holeCenter(holeCenter), m_holeRadius(holeRadius), m_size(size), m_defaultSurface(defaultSurface)
{
}

//------------------------------------------------------------------------------------
// Surfaces
//------------------------------------------------------------------------------------

void Level::AddSurfaceRect(Rectangle area, Surface surface)
{
    m_zones.push_back(SurfaceZone{ false, area, Vector2{ 0, 0 }, 0.0f, surface });
}

void Level::AddSurfaceCircle(Vector2 center, float radius, Surface surface)
{
    m_zones.push_back(SurfaceZone{ true, Rectangle{ 0, 0, 0, 0 }, center, radius, surface });
}

Surface Level::SurfaceAt(Vector2 position) const
{
    // Check zones from the LAST added to the first, so the top-most zone wins where
    // zones overlap. 'rbegin' / 'rend' walk the list backwards.
    for (auto it = m_zones.rbegin(); it != m_zones.rend(); ++it)
    {
        const bool inside = it->isCircle
            ? CheckCollisionPointCircle(position, it->center, it->radius)
            : CheckCollisionPointRec(position, it->area);

        if (inside) return it->surface;
    }
    return m_defaultSurface;   // Not in any zone
}

//------------------------------------------------------------------------------------
// Turrets
void Level::UpdateTurrets(const Ball& ball)
{
    for (Turret& turret : m_turrets) turret.AimAt(ball.GetPosition());
}

void Level::SetTime(float seconds)
{
    // Each obstacle works out its own position and angle from the time
    for (Obstacle& obstacle : m_obstacles) obstacle.SetTime(seconds);
}

// Win condition: ball touches the hole
bool Level::IsTouchingHole(const Ball& ball) const
{
    return CheckCollisionCircles(ball.GetPosition(), ball.GetRadius(), m_holeCenter, m_holeRadius);
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------

void Level::Draw() const
{
    // 1. The default surface covers the whole level
    DrawRectangleRec(GetBounds(), GetSurfaceInfo(m_defaultSurface).color);

    // 2. Surface zones, in the order they were added (later ones on top)
    for (const SurfaceZone& zone : m_zones)
    {
        const Color color = GetSurfaceInfo(zone.surface).color;
        if (zone.isCircle) DrawCircleV(zone.center, zone.radius, color);
        else               DrawRectangleRec(zone.area, color);
    }

    // 3. Tee: a white ring and dot marking where the first shot is taken
    DrawRing(m_teePosition, 30.0f, 33.0f, 0.0f, 360.0f, 48, Fade(RAYWHITE, 0.8f));
    DrawCircleV(m_teePosition, 4.0f, Fade(RAYWHITE, 0.8f));

    // 4. Hole
    DrawCircleV(m_holeCenter, m_holeRadius, BLACK);
    DrawCircleLinesV(m_holeCenter, m_holeRadius + 3.0f, DARKGRAY);

    // 5. Obstacles and turrets on top
    for (const Obstacle& obstacle : m_obstacles) obstacle.Draw();
    for (const Turret& turret : m_turrets)       turret.Draw();
}