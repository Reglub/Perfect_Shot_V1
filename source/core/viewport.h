#pragma once

#include <algorithm>
#include "raylib.h"
#include "core/config.h"

// Works out how the design size fits inside the real screen.
// Based on raylib's core_window_letterbox example.
namespace Viewport
{
    // How much the design is enlarged to fit the screen
    inline float Scale()
    {
        return std::min((float)GetScreenWidth() / Config::DesignWidth,
            (float)GetScreenHeight() / Config::DesignHeight);
    }

    // Where the design's top-left corner sits, so the picture is centred
    inline Vector2 Offset()
    {
        const float scale = Scale();
        return Vector2{ (GetScreenWidth() - Config::DesignWidth * scale) * 0.5f,
                        (GetScreenHeight() - Config::DesignHeight * scale) * 0.5f };
    }
}