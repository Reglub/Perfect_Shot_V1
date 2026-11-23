#pragma once

#include "raylib.h"

#include <vector>

// How high and how steep the ground is at a point
class Hills
{
public:
    void Add(Rectangle area, float roundness, float height, float falloff);

    float   HeightAt(Vector2 point) const;   // in pixels; flat ground is 0
    Vector2 SlopeAt(Vector2 point) const;    // points uphill; its length is how steep (height per pixel)
    bool    IsEmpty() const { return m_hills.empty(); }

private:
    struct Hill
    {
        Rectangle area;
        float     roundness;
        float     height;
        float     falloff;
    };

    // Signed distance to the hill's shape
    static float Distance(const Hill& hill, Vector2 point);

    std::vector<Hill> m_hills;
};
