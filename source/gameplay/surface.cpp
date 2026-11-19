#include "surface.h"

#include <algorithm>
#include <cctype>
#include <iterator>

namespace
{
    // One row per surface, in the SAME ORDER as the Surface enum in surface.h.
    // Friction = how much speed the ball loses each second (pixels/second per second).
    // Grip = how hard the surface grabs a ball that's sliding instead of rolling (after a hit, or with
    // spin). High grip: spin takes effect almost at once. Low grip: the ball skids, keeping its spin
    // until it reaches a grippier surface.
    // A full-power shot is 2400 px/s
    // These are starting values: tune them by feel.
    const SurfaceInfo SurfaceTable[] =
    {
        //  name     color                       friction   grip
        { "Felt", Color{  39, 119,  63, 255 },   300.0f,  1500.0f },
        { "Ice",  Color{ 170, 220, 245, 255 },    60.0f,   150.0f },
        { "Sand", Color{ 214, 190, 140, 255 },  1500.0f,  6000.0f },
    };
}
const SurfaceInfo& GetSurfaceInfo(Surface surface)
{
    // An enum class can be turned into a number: Felt = 0, Ice = 1, Sand = 2,
    // which is that surface's row in the table
    return SurfaceTable[static_cast<int>(surface)];
}

bool FindSurface(const std::string& name, Surface& surface)
{
    // Walk the table's rows, comparing names letter by letter, ignoring upper/lower case
    for (int row = 0; row < (int)std::size(SurfaceTable); ++row)
    {
        const std::string rowName = SurfaceTable[row].name;
        const bool same = rowName.size() == name.size()
            && std::equal(rowName.begin(), rowName.end(), name.begin(),
                [](char a, char b) { return std::tolower((unsigned char)a) == std::tolower((unsigned char)b); });

        if (same)
        {
            surface = static_cast<Surface>(row);   // the row number is the enum value
            return true;
        }
    }
    return false;
}