#pragma once

// Size, scale, and many rules of the game live here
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

    //--------------------------------------------------------------------------------
    // Gameplay tuning: change these to adjust how the game feels
    //--------------------------------------------------------------------------------

    // Ball speed at 100% power (centre hit), pixels/second.
    // How far the ball goes grows with speed squared, so small changes here matter a lot.
    constexpr float MaxShotSpeed = 2000.0f;

    // How hard a slope of 1 (45 degrees) pushes the ball downhill, pixels/second per second
    constexpr float SlopeStrength = 900.0f;

    // Fastest a ball can be going and still drop into the hole, pixels/second.
    // Any faster and it rolls over. (A full-power shot starts at MaxShotSpeed.)
    constexpr float HoleMaxSpeed = 500.0f;

    // Black holes
    // every black hole pulls the same; each level only chooses its size.
    // The pull grows from EdgePull at the edge of its reach to CorePull at the core.
    // EdgePull must stay above 60, or a ball could come to rest inside the pull
    // (the ball's stop speed of 1 pixel/second, gained in one 1/60 s step).
    constexpr float BlackHoleEdgePull = 500.0f;    // pixels/second per second
    constexpr float BlackHoleCorePull = 2500.0f;   // pixels/second per second
    constexpr float BlackHoleCoreSize = 0.16f;     // the swallowing core, as a fraction of the size (150 -> 24)

    // Side spin 
    // curves the ball's path (not real pool physics: it's for fun).
    // The turn happens over distance, not time, so the curve has the same shape at any power.
    constexpr float SpinCurveTurn = 110.0f;    // total turn in degrees for a strike offset of 1 (the furthest strike, 0.8, turns ~90)
    constexpr float SpinCurveLength = 400.0f;  // pixels: most of the turn happens within this distance

}
