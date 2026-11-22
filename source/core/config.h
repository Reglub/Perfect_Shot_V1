#pragma once

// Every size and scale in the game lives here (ARCHITECTURE.md, rule 2).
namespace Config
{
    // The size the game is designed for. All UI and level coordinates use this.
    constexpr int DesignWidth = 1600;
    constexpr int DesignHeight = 900;

    // The real window. Must be the same shape (16:9) as the design size.
    constexpr int WindowWidth = 1920;
    constexpr int WindowHeight = 1080;

    // The bar at the bottom of the screen. The level is shown only above it.
    constexpr int HudHeight = 100;
    constexpr int PlayAreaHeight = DesignHeight - HudHeight;

}
