#include "levelList.h"

namespace
{
    //--------------------------------------------------------------------------------
    // Level 1: "First Bank"
    // TEMP: the ice and sand zones are examples to see the surfaces; the real
    // level 1 redesign for Pool Golf comes once friction works.
    //--------------------------------------------------------------------------------
    Level BuildLevel1()
    {
        Level level(Vector2{ 180, 730 },        // Tee
        Vector2{ 1450, 160 }, 30.0f,       // Hole
        Vector2{ 1600, 900 },           // Level size
        Surface::Felt);                 // Default surface

        // Surface zones (later ones are drawn on top and win where they overlap)
        level.AddSurfaceRect(Rectangle{ 820, 700, 600, 150 }, Surface::Ice);    // Icy strip along the bottom
        level.AddSurfaceCircle(Vector2{ 1250, 330 }, 80.0f, Surface::Sand);    // Sand bunker near the hole

        level.AddObstacle(Obstacle::MakeRect(720, 0, 40, 480));     // Wall
        level.AddObstacle(Obstacle::MakeCircle(1000, 650, 55));     // Bumper
        level.AddObstacle(Obstacle::MakeRect(1050, 370, 200, 20).Rotating(60.0f));          // Spinning bar, 60 degrees a second
        level.AddObstacle(Obstacle::MakeCircle(450, 250, 35).Moving({ 0, 300 }, 4.0f));     // Bumper, 300 down and back every 4 seconds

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