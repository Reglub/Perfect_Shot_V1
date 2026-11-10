#pragma once

#include "raylib.h"

// The kinds of ground the ball can roll over. Each level has a default surface
// (usually Felt) plus zones of other surfaces laid on top.
enum class Surface
{
    Felt,   // Green billiard felt: normal friction
    Ice,    // Icy blue: very low friction, the ball slides a long way
    Sand    // Tan: high friction, the ball stops quickly

    // To add a surface: add it here AND add its row to the table in surface.cpp
};

// Everything the game needs to know about one surface
struct SurfaceInfo
{
    const char* name;       // For debugging or a future HUD ("Ice")
    Color       color;      // How it's drawn
    float       friction;   // How fast it slows the ball, in pixels per second, per second
};

// Look up a surface's info, e.g. GetSurfaceInfo(Surface::Ice).friction
const SurfaceInfo& GetSurfaceInfo(Surface surface);