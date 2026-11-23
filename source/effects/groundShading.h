#pragma once

#include "raylib.h"

class Hills;

// one sentence: draws the hills as light and shade over the ground

// Built once when a level starts: every pixel of the level is lit from the top-left,
// so slopes facing the light are a little lighter and slopes facing away a little darker.
// It's a see-through picture, drawn over the surfaces and under the actors.
class GroundShading
{
public:
    GroundShading(const Hills& hills, Rectangle bounds);
    ~GroundShading();

    // It holds a texture on the graphics card, so copying makes no sense
    GroundShading(const GroundShading&) = delete;
    GroundShading& operator=(const GroundShading&) = delete;

    void Draw() const;   // in level coordinates: between the camera's Begin and End

private:
    Texture2D m_texture = {};   // id 0: no hills, nothing to draw
    Vector2   m_position = { 0, 0 };

    static constexpr float ShadeStrength = 0.6f;   // how much a slope of 1 (45 degrees) lightens or darkens
    static constexpr float MaxShade = 0.45f;       // never more see-through black or white than this
};
