#pragma once

#include "gameplay/level.h"

// Every level's layout lives here, so designing a level means editing one function.
// Levels are numbered from 1, matching the main menu.
namespace LevelList
{
    bool  Exists(int number);   // Has this level been made yet?
    Level Build(int number);    // Layout for a level (level 1 if the number doesn't exist)
}