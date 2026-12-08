#include "gameplay/level.h"

#include <algorithm>

Level::Level(Vector2 teePosition, Vector2 size, Surface defaultSurface)
    : m_teePosition(teePosition), m_size(size), m_defaultSurface(defaultSurface)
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
// Actors
//------------------------------------------------------------------------------------

void Level::RemoveDestroyed()
{
    m_actors.erase(std::remove_if(m_actors.begin(), m_actors.end(),
        [](const std::unique_ptr<Actor>& actor) { return actor->IsDestroyed(); }), m_actors.end());
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------

void Level::DrawGround() const
{
    DrawRectangleRec(Rectangle(-5000, -5000, m_size.x + 10000, m_size.y + 10000), DARKGRAY);

    //Wooden rail
    const float rail = 40.0f;
    const Rectangle b = GetBounds();
    DrawRectangleLinesEx(Rectangle{ b.x - rail, b.y - rail, b.width + rail * 2, b.height + rail * 2 }, rail, DARKGRAY);



    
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
}