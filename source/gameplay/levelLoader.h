#pragma once

#include "gameplay/level.h"

// one sentence: reads levels from text files

// Reads levels from text files: assets/levels/level1.txt, level2.txt, ...
// Each line places one thing; the first word says what. Lines starting with # are notes.
//
//   size     1600 800 felt                    level width, height, default surface
//   tee      180 530                          where the ball starts
//   zone     ice  rect   820 650 600 150      a patch of surface: x y width height
//   zone     sand circle 1250 330 80          ...or centreX centreY radius
//   hill     190 140 80 80 r 1 h 60 f 110     hill: x y, width, length, roundness, height, falloff
//   hole     1450 160 30                      centreX centreY radius
//   obstacle rect   720 0 40 480              x y width height
//   obstacle circle 1000 650 55               centreX centreY radius
//       ...either can end with:  move dx dy seconds   and/or   spin degreesPerSecond
//   turret   1460 680                         centreX centreY
//   blackhole 900 250 25 pull 160 strength 900   centreX centreY radius (swallows the ball inside it),
//                                                 pull: how far it reaches, strength: its pull at the centre
// 
//   key      400 600 18 channel 1              centreX, centreY, radius, channel (1-4) of the key and the doors it opens
//   door     720 480 40 120 channel 1 open 0 -120 1.5                centreX, centreY, width, height, channel 1-4, open time in seconds
//
// This is the only place that turns words into actor kinds. A new kind of actor
// needs a new keyword here; Level and Match don't change.
namespace LevelLoader
{
    bool  Exists(int number);   // is there a file for this level?
    Level Load(int number);     // an empty level if the file is missing (a warning is logged)
}
