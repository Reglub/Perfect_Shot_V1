#include "effects/groundShading.h"
#include "gameplay/hills.h"

#include "raymath.h"

#include <cmath>
#include <vector>

GroundShading::GroundShading(const Hills& hills, Rectangle bounds)
    : m_position{ bounds.x, bounds.y }
{
    if (hills.IsEmpty()) return;

    const int width = (int)bounds.width;
    const int height = (int)bounds.height;

    // 1. The height of every pixel, worked out once. The grid is one pixel bigger on every side,
    //    so each pixel has neighbours to compare with.
    std::vector<float> heights((width + 2) * (height + 2));
    for (int y = -1; y <= height; ++y)
        for (int x = -1; x <= width; ++x)
            heights[(y + 1) * (width + 2) + (x + 1)] = hills.HeightAt(Vector2{ bounds.x + x + 0.5f, bounds.y + y + 0.5f });
    auto at = [&](int x, int y) { return heights[(y + 1) * (width + 2) + (x + 1)]; };

    // 2. Each pixel's shade, from its slope and the light. GenImageColor makes 4 bytes per pixel
    //    (red, green, blue, alpha), the same as raylib's Color, so the pixels can be written directly.
    Image image = GenImageColor(width, height, BLANK);
    Color* pixels = (Color*)image.data;
    const Vector2 toLight = Vector2Normalize(Vector2{ -1.0f, -1.0f });   // the light is up and to the left

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            // The slope points uphill. Ground that rises away from the light faces it, so it's lit.
            const Vector2 slope = { (at(x + 1, y) - at(x - 1, y)) / 2.0f, (at(x, y + 1) - at(x, y - 1)) / 2.0f };
            const float shade = -Vector2DotProduct(slope, toLight) * ShadeStrength;
            pixels[y * width + x] = (shade > 0.0f) ? Fade(WHITE, fminf(shade, MaxShade)) : Fade(BLACK, fminf(-shade, MaxShade));
        }
    }

    // 3. Onto the graphics card; the picture in memory isn't needed after that
    m_texture = LoadTextureFromImage(image);
    UnloadImage(image);
}

GroundShading::~GroundShading()
{
    if (m_texture.id != 0) UnloadTexture(m_texture);
}

void GroundShading::Draw() const
{
    if (m_texture.id != 0) DrawTextureV(m_texture, m_position, WHITE);
}
