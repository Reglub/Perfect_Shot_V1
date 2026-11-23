#include "gameplay/hills.h"
#include "raymath.h"
#include <cmath>

void Hills::Add(Rectangle area, float roundness, float height, float falloff)
{
    m_hills.push_back(Hill{area, roundness, height, falloff });
}

// A rectangle with rounded corners. Roundness 1 rounds them by half the shorter side, so a square
// becomes a circle and a long one a ridge with round ends; roundness 0 keeps them sharp.
float Hills::Distance(const Hill& hill, Vector2 point)
{
    const float corner = hill.roundness * fminf(hill.area.width, hill.area.height) / 2.0f;
    const Vector2 center = { hill.area.x + hill.area.width / 2.0f, hill.area.y + hill.area.height / 2.0f };
    const Vector2 out = { fabsf(point.x - center.x) - (hill.area.width / 2.0f - corner),
                          fabsf(point.y - center.y) - (hill.area.height / 2.0f - corner) };

    const float outside = Vector2Length(Vector2{ fmaxf(out.x, 0.0f), fmaxf(out.y, 0.0f) });
    const float inside = fminf(fmaxf(out.x, out.y), 0.0f);
    return outside + inside - corner;
}

float Hills::HeightAt(Vector2 point) const
{
    float height = 0.0f;
    for (const Hill& hill : m_hills)
    {
        // 1 on the shape (and inside it), 0 at the end of the falloff, and smoothstep between,
        // so the slope eases in and out instead of starting with a sharp edge
        const float t = Clamp(1.0f - Distance(hill, point) / hill.falloff, 0.0f, 1.0f);
        height += hill.height * t * t * (3.0f - 2.0f * t);
    }
    return height;
}

// How much the height changes from one pixel to the next, measured across the point
Vector2 Hills::SlopeAt(Vector2 point) const
{
    return Vector2{
        (HeightAt(Vector2{ point.x + 1.0f, point.y }) - HeightAt(Vector2{ point.x - 1.0f, point.y })) / 2.0f,
        (HeightAt(Vector2{ point.x, point.y + 1.0f }) - HeightAt(Vector2{ point.x, point.y - 1.0f })) / 2.0f
    };
}
