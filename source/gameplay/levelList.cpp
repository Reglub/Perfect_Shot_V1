#include "gameplay/levelList.h"

namespace
{
    //--------------------------------------------------------------------------------
    // Level 1: "First Bank"
    //--------------------------------------------------------------------------------
    Level BuildLevel1()
    {
        Level level(Vector2{ 180, 730 },                // Ball start
            Rectangle{ 60, 620, 240, 220 },     // Start zone
            Vector2{ 1450, 160 }, 30.0f);       // Hole

        level.AddObstacle(Obstacle::MakeRect(720, 0, 40, 480));       // Wall from the top
        level.AddObstacle(Obstacle::MakeCircle(1000, 650, 55));       // Bumper

        level.AddTurret(Turret(Vector2{ 1460, 680 }));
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