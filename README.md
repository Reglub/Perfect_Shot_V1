Perfect Shot

A top-down pool-cue golf game written in C++ with raylib and Box2D. Line up your shot, choose where the cue strikes the ball to add spin, pull back for power, and sink the ball in as few strokes as you can. Play alone, or with up to 4 friends on one machine.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////

Features

The shot:
A three-phase pool-cue shot: aim, choose the strike point on the ball, then set the power
Real spin: a high hit gives topspin, a low hit gives backspin, and an off-centre hit gives side spin that bends rebounds

The course:
Box2D collisions against walls, bumpers, sliding and spinning obstacles
Surfaces with their own friction and grip: felt, ice and sand
Hills and bowls that push the ball downhill, with light-and-shade drawing so you can read the slopes
Hazards and puzzles: black holes that pull the ball in, keys and doors
Levels loaded from simple text files, so new levels need no code changes

Multiplayer (1–4 players, one machine):
Classic: take turns. Balls collide, so you can knock other players into hazards
Chaos: everyone plays at once. Shoot whenever your own ball is still, and the camera always shows the whole level
Controller support: mouse, gamepads, or both
Balls that start on top of each other pass through one another until they are clear, so nobody gets shoved off the tee

Everything else:
A camera that follows the ball, zooms, and has a map view
Colour themes (four difficulty themes, each in light and dark)
Best scores per level, with levels unlocking as you go

////////////////////////////////////////////////////////////////////////////////////////////////////////////////

Controls:

Change the aim / strike point / power
Move the mouse
Left stick

Lock this phase (in phase 3: shoot)
Left click
A (Xbox) / Cross (PlayStation)

Back one phase
Right click
B (Xbox) / Circle (PlayStation)

Look around while aiming
WASD / arrow keys

Zoom
Mouse wheel

Back to the ball
Space

Map view
F

Restart the level
R

Back to the menu
Esc

Fullscreen
F11

Which device is whose: in single player and Classic, any mouse or controller works. In Chaos, player 1 uses the mouse and players 2–4 use controllers 1–3.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////

Building
You need: Windows, Visual Studio (2022 or newer) with the Desktop development with C++ workload, and vcpkg with Visual Studio integration turned on.

Clone the repository:

git clone https://github.com/Reglub/Perfect_Shot_V1.git
Open Perfect_Shot_V1.slnx in Visual Studio.
Pick the x64 configuration and build. vcpkg installs raylib and Box2D from vcpkg.json on the first build.
Run it from Visual Studio, so the game finds the assets folder.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////

How the code is organised:

The game is split into layers, and each layer may only use the ones below it. The full rules are in ARCHITECTURE.md.

source/
  core/       main loop, window, input, camera, config, events
  screens/    one screen per thing the player can be doing (menu, play, exit prompt)
  gameplay/   the match, the level, the shot, the level loader, surfaces and hills
  actors/     everything placed on a level: ball, hole, obstacles, black holes, keys, doors
  physics/    the only place that uses Box2D, plus the spin model
  ui/         HUD, themes, high scores
  effects/    trail, particle bursts, ground shading
  audio/      sounds and music

Some of the main ideas:

The match is a pure simulation. Match runs in fixed 1/60 s steps and never reads input, the window or the clock. The play screen feeds it time and shots, and decides how to draw what it holds.
Events, not direct calls. Actors and physics announce what happened (BallInHole, ShotFired…). The rules, the HUD, the effects and the audio each react on their own, so adding a sound never touches the physics.
Input as plain data. Devices are read into a small PlayerInput struct, so the shot code doesn't know (or care) whether it came from a mouse or a controller.
New content is added, not edited in. A new obstacle is one new .h/.cpp pair in actors/ plus a line in a level file.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////

Who did what:

Perfect Shot was made by Michael Persaud, Eren Ayaz and Michael Bulger.

Michael Bulger (@Reglub)
Architecture refactor: reorganised the code into layers (core, screens, gameplay, actors, physics, ui, effects), with a fixed-step simulation, an event system, and a screen stack, so new features stop forcing changes across the code
Box2D physics and spin physics: replaced the hand-written collision code with Box2D behind a small physics layer, including moving and spinning obstacles and collision layers. Added 3d spin physics on top of Box2D’s spin physics (I didn’t realize there was a Box3D).
Local multiplayer: 1–4 players, with Classic (turns) and Chaos (everyone at once) modes, the turn order, the rule that lets overlapping balls pass through each other, and the multiplayer scoreboard
Controller support: an input layer that turns the mouse and up to 4 gamepads into the same player actions
Multiplayer HUD and visuals: a panel per player in Chaos, player numbers on balls, outlined aim lines with player numbers, and player-coloured cues
Level builder: can build levels from text files
The shot: all 3 phases and graphics with the cue, the spin selector, and power gauge.

Eren Ayaz
Main menu and themes: light and dark mode, a colour theme for each difficulty, level pages, progress reset, changelog and credits, plus a matching exit prompt Level progress: beating a level saves your score and unlocks the next one
Moving obstacles: sliding bumpers and spinning bars, with ball spin from glancing hits 
Gameplay HUD: a bottom bar with strokes, shot phases, controls, and power, strike and angle gauges 
Controls: borderless fullscreen (F11), Escape back to the menu, and a locked mouse that aims by movement 
Topography: hills, ridges and bowls that push and curve the ball, shaded so the slopes show 
Black hole: pulls the ball in and swallows it for a one-stroke penalty, with spiralling particles 
Keys and doors: keys that slide doors open, linked by colour-coded channels
Levels 10–18: the last nine levels 
Project upkeep: cleaned build and vcpkg files out of git, moved raygui to vcpkg, and merged the team's branches 

Michael Persaud
Camera: added zooming functionality on the camera 
Level Design: added initial 9 levels
Borders: each level is enclosed and the camera can go a little past the edge of the level 
Audio: added audio sfx and lobby/game music 

Built with
raylib: window, input, drawing and audio
raygui: menu buttons and styles
Box2D: collisions and rigid-body physics
vcpkg: libraries
