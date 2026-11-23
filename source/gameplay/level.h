#pragma once

#include "raylib.h"
#include "gameplay/surface.h"
#include "gameplay/hills.h"
#include "actors/actor.h"

#include <memory>
#include <utility>
#include <vector>

// one sentence: template for level class

// One level: the ground (its size, surfaces and tee) and every actor placed on it.
// It holds actors as Actors, so it never needs to know which kinds exist:
// LevelLoader decides what goes in, and the Match runs them.
class Level
{
public:
    Level(Vector2 teePosition, Vector2 size = Vector2{}, Surface defaultSurface = Surface::Felt);

    // Surface zones are laid on top of the default surface. Where zones overlap,
    // the one added LAST wins (it's drawn on top, and it's what the ball feels).
    void AddSurfaceRect(Rectangle area, Surface surface);
    void AddSurfaceCircle(Vector2 center, float radius, Surface surface);

    // Hills and bowls: the loader adds them, the match reads their slope, the screen shades them
    Hills&       GetHills() { return m_hills; }
    const Hills& GetHills() const { return m_hills; }

    // Create an actor in the level and return it, e.g. Spawn<Hole>(Vector2{ 1450, 160 }, 30.0f).
    // Actors are drawn in the order they're spawned.
    template <class T, class... Args>
    T& Spawn(Args&&... args)
    {
        auto actor = std::make_unique<T>(std::forward<Args>(args)...);
        T& spawned = *actor;
        m_actors.push_back(std::move(actor));
        return spawned;
    }

    std::vector<std::unique_ptr<Actor>>& GetActors() { return m_actors; }
    const std::vector<std::unique_ptr<Actor>>& GetActors() const { return m_actors; }
    void RemoveDestroyed();   // drop every actor that has been destroyed

    void DrawGround() const;   // surfaces and the tee (the actors are drawn by whoever runs them)

    // What's under a point (the ball checks its centre)
    Surface SurfaceAt(Vector2 position) const;

    Vector2   GetTeePosition() const { return m_teePosition; }
    Rectangle GetBounds() const { return Rectangle{ 0, 0, m_size.x, m_size.y }; }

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

    Vector2 m_teePosition;
    Vector2 m_size;
    Surface m_defaultSurface;
    Hills   m_hills;

    std::vector<SurfaceZone> m_zones;
    std::vector<std::unique_ptr<Actor>> m_actors;   // drawn in this order
};