#include "gameplay/levelList.h"

namespace
{
    //--------------------------------------------------------------------------------
    // Level 1: "First Bank"
    //--------------------------------------------------------------------------------
    Level BuildLevel1()
    {
        Level level(Vector2{ 180, 730 },                // Puck start
            Rectangle{ 60, 620, 240, 220 },     // Start zone
            Vector2{ 1450, 160 }, 30.0f);       // Hole

        level.AddObstacle(Obstacle::MakeRect(720, 0, 40, 480));       // Wall from the top
        level.AddObstacle(Obstacle::MakeCircle(1000, 650, 55));       // Bumper
        level.AddObstacle(Obstacle::MakeRect(1050, 370, 200, 20).Rotating(60.0f));          // Spinning bar, 60 degrees a second
        level.AddObstacle(Obstacle::MakeCircle(450, 250, 35).Moving({ 0, 300 }, 4.0f));     // Bumper, 300 down and back every 4 seconds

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