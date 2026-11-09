#include "levelList.h"

namespace
{
    //--------------------------------------------------------------------------------
    // Level 1: "First Bank"
    // Level is 1600 x 900 (the window size for now). (0, 0) is the top-left corner.
    // TEMP: the ice and sand zones are examples to see the surfaces; the real
    // level 1 redesign for Pool Golf comes once friction works.
    //--------------------------------------------------------------------------------
    Level BuildLevel1()
    {
        Level level(Vector2{ 180, 730 },        // Tee
        Vector2{ 1450, 160 }, 30.0f),       // Hole
        Vector2{ 1600, 900 },           // Level size
        Surface::Felt);                 // Default surface

        // Surface zones (later ones are drawn on top and win where they overlap)
        level.AddSurfaceRect(Rectangle{ 820, 700, 600, 150 }, Surface::Ice);    // Icy strip along the bottom
        level.AddSurfaceCircle(Vector2{ 1250, 330 }, 80.0f, Surface::Sand);    // Sand bunker near the hole

        level.AddObstacle(Obstacle::MakeRect(720, 0, 40, 480));     // Wall
        level.AddObstacle(Obstacle::MakeCircle(1000, 650, 55));     // Bumper

        level.AddTurret(Turret(Vector2{ 1460, 680 }));              // turret
        return level;
    }
}

namespace LevelList
{
    bool Exists(int number)
    {
        return number == 1;   // Add new level numbers here as they're made
    }

    Level Build(int number)
    {
        switch (number)
        {
        case 1:  return BuildLevel1();
        default: return BuildLevel1();   // Not made yet
        }
    }
}