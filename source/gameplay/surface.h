#pragma once

#include "raylib.h"
#include <string>

// one sentence: holds data on the surfaces in the game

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
    float       friction;   // How fast it slows a rolling ball, in pixels per second squared
    float       grip;       // How hard it grabs a sliding ball (and its spin), in the same units
};

// Look up a surface's info, e.g. GetSurfaceInfo(Surface::Ice).friction
const SurfaceInfo& GetSurfaceInfo(Surface surface);

// Find a surface by its name ("ice", "Ice" and "ICE" all work). False if there's no such surface.
bool FindSurface(const std::string& name, Surface& surface);