#pragma once

#include "gameplay/level.h"

// one sentence: reads levels from text files

// Reads levels from text files: assets/levels/level1.txt, level2.txt, ...
// Each line places one thing; the first word says what. Lines starting with # are notes.
//
//   size     1600 900 felt                    level width, height, default surface
//   tee      180 730                          where the ball starts
//   zone     ice  rect   820 700 600 150      a patch of surface: x y width height
//   zone     sand circle 1250 330 80          ...or centreX centreY radius
//   hole     1450 160 30                      centreX centreY radius
//   obstacle rect   720 0 40 480              x y width height
//   obstacle circle 1000 650 55               centreX centreY radius
//       ...either can end with:  move dx dy seconds   and/or   spin degreesPerSecond
//   turret   1460 680                         centreX centreY
//
// This is the only place that turns words into actor kinds. A new kind of actor
// needs a new keyword here; Level and Match don't change.
namespace LevelLoader
{
    bool  Exists(int number);   // is there a file for this level?
    Level Load(int number);     // an empty level if the file is missing (a warning is logged)
}
