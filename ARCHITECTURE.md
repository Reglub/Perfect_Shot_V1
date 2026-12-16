# Pool Golf (Perfect Shot): Architecture

This page describes the game **as it is built** (branch `michael2`), the rules every
change must follow, and what is still planned. Every change, written by a person or by
an AI, must follow these rules. If a rule blocks you, change the rule here first, in
its own commit, and tell the team.

The design leaves room for what is planned: a level builder, more screens
(leaderboards, lobbies), more hazards, player-editable game rules, curved course edges,
and online multiplayer.

**Naming.** Where a class plays the same role as an Unreal Engine class, it takes the
Unreal name (`Actor`, `HUD`, pawn). We do not copy Unreal's letter prefixes (`AActor`),
its deep inheritance, or ticking on everything. If you borrow a name, follow the role
that goes with it.

**The one-sentence test.** Every class must be describable in one sentence without
"and". Each header starts with that sentence (`// one sentence: ...`). A class that
coordinates others may own many parts, but must keep its maths in small, named steps.

## 1. Folders: who may include whom

| Folder | Job | May include | Must never |
|---|---|---|---|
| `physics/` | Wraps Box2D, and the spin maths Box2D can't do | Box2D, raylib maths, std | Include any other project folder (values it needs are passed in) |
| `actors/` | Everything placed in a level | `core/event.h`, `core/config.h`, `physics/physics.h` | Include `gameplay/`, `ui/`, `audio/`, `effects/`, `screens/`; call raylib input or window functions |
| `gameplay/` | The match, the level, the ground, the rules, the cue | `actors/`, `physics/`, `core/config.h`, `core/event.h` | Include `audio/`, `effects/`, `screens/` or Box2D; call raylib input, window or clock functions |
| `effects/`, `ui/`, `audio/` | Show and play what happened | `gameplay/` (read only), `core/` | Change gameplay state |
| `screens/` | One screen per thing the player can be doing | Everything | Contain game rules or maths |
| `core/` | Main loop, window, input, camera, config, events | raylib, std; `Game` alone may include other folders to create what it owns | Contain game rules |

**Only files in `physics/` include Box2D.** Everything else uses our own types:
`BodyId`, `BodyType`, `CollisionShape`, `Collision`, `RayHit`. Physics does not know
what a ball, bullet or obstacle is.

**Known exceptions (to fix, see the checklist):**
- `gameplay/shot.*` includes `core/gameCamera.h` and `core/input.h`: the cue reads a
  `PlayerInput` (plain data, fine) and places its spin picture on screen with the
  camera (drawing that belongs in `ui/`).
- `gameplay/match.*` includes `ui/highScore.h` to submit a best score. Scores should
  move to `save/` behind an interface.

## 2. Every fact lives in one place

- **`core/config.h` holds the game's size and its rules.** Window and design sizes,
  the HUD height, and every gameplay value a player might one day change: shot speed,
  slope strength, hole speed limit, black hole pull, spin curve. When rules become
  editable, this section becomes a `Rules` struct (see the checklist).
- **Purely visual numbers stay with the class that draws them** (dot counts, glow
  sizes, cue length, sign spacing). Players won't tune them.
- **Per-level values live in the level file** (a black hole's size, a hill's height).
  Config may hold a global value or multiplier for them, never a copy.
- `physics/` can't read config: values it needs are passed in as parameters
  (`spinPhysics::StartCurve(side, Config::SpinCurveTurn, Config::SpinCurveLength)`).
- Number of levels: asked from `LevelLoader::Exists`. Menus never hold their own count.
- A table indexed by an enum (like the surface table) lists its rows in the enum's
  order, and a comment on the enum says where the table is.
- A value that may be missing is `std::optional`, not `0` or `-1`.

## 3. Level units and screen pixels are different

- Gameplay works in level pixels. Box2D works in metres; `physics/` converts with its
  one scale (`PixelsPerMetre = 50`), so everything passed to it stays in pixels.
- The game is designed at 1600 x 900. `Window` scales that to the real window; the
  mouse reports design pixels.
- `GameCamera` belongs to the play screen. The match never sees it.
- Things leave the level at its bounds (invisible edge walls), not at the screen edge.

## 4. Tick changes state; Draw only reads it

- `Draw() const` means it. No `mutable` members.
- raygui draws and handles clicks in one call, so screens that use it get a
  non-const `Gui()`, called in the draw phase. It is the only place allowed to both
  draw and change state.

## 5. Shots in, events out

The match changes only through its own steps and `Match::LaunchBall`, and reports what
happened only through events.

```cpp
enum class EventType { PawnSpawned, ShotFired, ShotEnded, BallStopped, BallHitWall,
                       BallHitByBullet, BallInHole, BallInBlackHole, TurretFired, KeyCollected };
struct Event { EventType type; Vector2 position; float strength; float angle;
               const Actor* actor; int channel; };
```

- **Shots in.** `Shot` turns one player's input into a direction, power and strike
  point. The play screen passes them to `Match::LaunchBall`, the only way a ball is
  launched. An AI player would produce the same call.
- **Actors announce.** An actor calls `Emit(event)` during its `Tick`; the match
  collects the actor's outbox after the tick (`TakeEvents`).
- **Delivery order.** `Match::Deliver` hands each event, in order, to: the rules
  (`ApplyRules`) first, then every actor that is an `EventListener`, then the outside
  listeners (`HUD`, `Effects`, `Audio`).
- **Listeners implement one interface**, `EventListener::OnEvent`. Inside `OnEvent` a
  listener may change only itself; it never reaches into the match.
- Actors learn which actors are balls from `PawnSpawned`, never by searching.
- No `SomethingRequested()` flags that are polled and cleared.

## 6. The match is a pure simulation

- The match advances in fixed steps of 1/60 s, always. `Update(frameTime)` runs as many
  steps as fit, and keeps the remainder. The same shot always plays out the same.
- Code in `gameplay/` and `actors/` uses no raylib input, no window size, no real
  clock, and no unseeded random numbers.
- A new `Match` is built for every level start and restart, by building a new
  `PlayScreen`. There are no `Reset()` functions that set fields back by hand.

```cpp
void Match::Step()
{
    TickActors();       // actors move themselves and announce things
    StepPhysics();      // ground and pulls push the balls, Box2D moves them, bullets cast rays
    Settle();           // once the shooter's ball stops, the others get SettleTime, then stop
    Deliver();          // every waiting event: rules, then actors, then listeners
    RemoveDestroyed();  // destroyed actors, and anything that left the level
}
```

**What acts on a ball each step** (`Match::PushBall`, in this order):

1. **Slope**: the hills push it downhill (`Config::SlopeStrength`), before friction,
   so on a gentle slope friction holds it still.
2. **Ground**: `spinPhysics::RollOnGround` applies grip while it slides (where topspin
   and backspin take effect) and rolling friction once it rolls, from the surface
   under it.
3. **Side spin curve**: the path turns a little for every pixel travelled, fading
   with distance (`spinPhysics::CurveStep`). Velocity and roll turn together.
4. **Pulls**: every actor's `PullAt` (black holes), after friction, so friction can
   never hold a ball inside a pull.

If a phase grows past about 20 lines, split it.

## 7. Rules, modes and players

The rules live in `Match` (`ApplyRules`, `CanShoot`, `NextTurn`), and each player's
facts in `Match::PlayerState` (ball, strokes, start, last shot position, finished,
ghost).

- **Stroke play**: every shot is one stroke; fewer is better.
- **Classic**: players take turns in order, skipping anyone whose ball is in the
  hole. A turn ends once every ball is still.
- **Chaos**: everyone shoots at once, whenever their own ball is still. Balls start
  slightly apart near the tee.
- **Penalties**: a bullet hitting a ball during its own shot is +1 stroke and back to
  where it was shot from. A black hole sends a ball back to its start (+1 stroke if
  it was during its own shot).
- **Ghosts**: a ball placed on top of another passes through balls until it overlaps
  none.
- **Win**: every ball is in the hole. With one player, the strokes are saved as the
  level's best if better.

`HUD` reads the match through its read-only getters; it never works out strokes
itself.

## 8. New content is added, not edited in

Everything placed in a level is an `Actor`:

```cpp
class Actor
{
public:
    virtual void Tick(float dt) {}                          // once per fixed step
    virtual void Draw() const = 0;
    virtual Collision GetCollision() const { return {}; }   // what kind of body, what shape
    virtual Vector2 PullAt(Vector2 point) const { return {}; }
protected:
    void Emit(const Event& event);                          // announce something
};
```

An actor that needs to hear events also derives from `EventListener`. Every actor
derives straight from `Actor`; hierarchies stay one level deep.

Adding an obstacle, hazard or pickup should touch exactly:

1. One new `.h`/`.cpp` pair in `actors/`.
2. Its keyword in `LevelLoader` (the only place that turns words into actor kinds).
3. Level data.

If you need to edit `physics/`, `Match`, `Level` or a screen to add an object, stop:
the design is missing something. Fix the design first.

The same goes for the rest:

- **Screens** implement `Screen` (`Tick`, `Draw`, `Gui`) and live on `ScreenStack`.
  `Tick` and `Gui` return a `ScreenRequest`: stay, push, pop, replace or quit. Only
  the top screen ticks; screens under an overlay are still drawn.
- **Ground** is two parts of `Level`: surfaces (a default plus rectangle and circle
  zones, with friction and grip from the surface table) and `Hills` (heights from
  signed distance fields; the slope is read from them).
- **Collision** comes from each actor's `GetCollision()`: `Static`, `Kinematic`
  (moved by its own `Tick`, pushes the ball) or `Dynamic` (the ball). The match adds
  the bodies.
- **Levels** are text files in `assets/levels/`, one thing per line:

```
size      1600 800 felt                  width height default-surface
tee       180 530                        where the ball starts
zone      ice  rect   820 650 600 150    x y width height (or: circle cx cy radius)
hill      190 140 80 80 h 60 f 110       x y width length, height (negative: a dip), falloff, optional r roundness
hole      1450 160 30                    cx cy radius
obstacle  rect 720 0 40 480              (or: circle cx cy radius); may end with  move dx dy seconds  and/or  spin degreesPerSecond
turret    1460 680                       cx cy
blackhole 900 250 150                    cx cy size (how far the pull reaches; pull and core size come from config)
key       400 600 18 channel 1           cx cy radius, the channel of the doors it opens
door      720 480 40 120 channel 1 open 0 -120 1.5    x y width height, channel, slide offset, seconds
```

Only add an interface where there will be two implementations.

## 9. Lifetimes match meaning

- Starting or restarting a level builds a new `Match`.
- An object is fully usable as soon as its constructor finishes.
- Every object has one owner (a plain member or a `std::unique_ptr`). Everyone else
  holds a reference or pointer and must not outlive the owner.
- Members are created top to bottom, so declaration order matters (`Window` before
  everything in `Game`; `Physics` before `Level` in `Match`, so bodies outlive actors).

## 10. Comments

- A comment says what the code does now. Remove "will be added later" once it is.
- Keep the "From raylib: <example name>" notes.

## Class list

### `core/`

| Class | One sentence |
|---|---|
| `Game` | Runs the main loop until the player quits. |
| `Window` | Opens the window and scales the design screen to fit it. |
| `Config` | Holds the game's sizes and rules in one place. |
| `Input` | Turns the mouse and gamepads into what a player is doing (`PlayerInput`). |
| `GameCamera` | Decides which part of the level is on screen. |
| `Event`, `EventListener` | What can happen in a match, and the interface for hearing it. |

### `screens/`

| Class | One sentence |
|---|---|
| `Screen` | Promises `Tick`, `Draw` and `Gui`. |
| `ScreenStack` | Keeps the open screens and ticks the top one. |
| `MenuScreen` | Lets the player pick a level and settings. |
| `PlayScreen` | Shows one match and feeds it the players' shots. |
| `ExitPrompt` | Asks the player to confirm quitting. |

### `gameplay/`

| Class | One sentence |
|---|---|
| `Match` | Plays one game of golf on one level and announces what happened. |
| `Level` | Holds the ground and every actor on it. |
| `LevelLoader` | Reads a level from its text file. |
| `Surface` table | Gives each kind of ground its colour, friction and grip. |
| `Hills` | Answers how high and how steep the ground is at a point. |
| `Shot` | Turns one player's input into a shot, in three phases (angle, spin, power). |

### `actors/`

| Class | One sentence |
|---|---|
| `Actor` | Is anything placed in a level. |
| `Ball` | Is the pawn a player hits. |
| `Hole` | Announces a ball that drops in slowly enough. |
| `Obstacle` | Blocks the ball, standing still, sliding or spinning. |
| `Turret` | Aims at the ball and fires on a schedule. |
| `Bullet` | Flies straight until it hits something. |
| `BlackHole` | Pulls balls in and swallows them. |
| `Key` | Opens the doors on its channel when a ball touches it. |
| `Door` | Slides out of the way when its key is collected. |

### `physics/`

| Class | One sentence |
|---|---|
| `Physics` | Moves bodies and reports hits, using Box2D. |
| `spinPhysics` | Does the spin maths Box2D can't: strike, roll and curve. |

### `effects/`, `ui/`, `audio/`

| Class | Folder | One sentence |
|---|---|---|
| `Effects` | `effects/` | Turns events into trails and bursts. |
| `Trail` | `effects/` | Draws a fading tail behind the ball. |
| `Particles` | `effects/` | Draws short bursts of dots. |
| `GroundShading` | `effects/` | Draws the shape of the ground over the surfaces (shading and +/- signs). |
| `HUD` | `ui/` | Shows the match's text and messages. |
| `Theme` | `ui/` | Supplies the UI colours for each difficulty and mode. |
| `HighScores` | `ui/` | Keeps each level's best score in a local file. |
| `Audio` | `audio/` | Plays sounds and music for events. |

### Who listens to events

`Hole`, `BlackHole`, `Turret`, `Key` and `Door` (as actors), then `HUD`, `Effects` and
`Audio`. The play screen adds the outside listeners to the match.

### Who owns what

- `Game` owns `Window`, `Audio`, `HighScores` and `ScreenStack`, and hands screens a
  `Services` struct (scores and sound).
- `ScreenStack` owns the screens.
- `PlayScreen` owns one `Match`, `GameCamera`, `GroundShading`, one `Shot` per
  player, `Effects` and `HUD`.
- `Match` owns `Physics` and `Level`, the players' states, and the list of listeners
  (pointers, not owned).
- `Level` owns the actors, the surface zones and `Hills`.

## Where we differ from the original plan

The first version of this page was a target. These parts were built differently, on
purpose or for now:

| Planned | Built | Why / next step |
|---|---|---|
| `GameInstance`, `PlayerCamera`, `PlayerController` | `Game`, `GameCamera`, `Shot` | Same roles; raylib already has a `Camera` |
| `World` | `Level` (holds things) and `Match` (runs them) | Simpler; it passes the one-sentence test |
| `GameMode`, `GameState`, `PlayerState` classes | Rules in `Match`, `Match::PlayerState` struct | Split out when rules become editable |
| `ActorFactory` | Keywords in `LevelLoader` | Needed once the level builder writes levels |
| `Landscape` interface | `Level` surfaces + `Hills` | Only one implementation so far |
| `Scores` interface in `save/` | `HighScores` in `ui/` | Move with online scores |
| Tuning numbers sit with the thing they tune | Gameplay rules in `config.h` | So rules can become player options |

## Not built until needed

Networking code, a full entity-component system, a custom UI framework. The seams
above are enough to add them later without a redesign.

## Working with AI

1. Paste this whole page at the start of every session.
2. Before any code, make it list the files it will create and the files it will edit.
   Compare that list with rule 8.
3. Reject shortcuts: a new flag passed up through two classes, an include that
   breaks the table in rule 1, a number that already exists in `config.h`.
4. Changes are explained in chat and typed in by us, so we understand every line.

## Next steps checklist

- [ ] `Rules` struct with the defaults from `config.h`, given to `Match` when it is made,
      so a lobby screen can edit the rules
- [ ] Pass `physics.cpp`'s `Bounciness`, `Grip` and `SpinFade` in from the rules
- [ ] Move the spin picture's drawing out of `Shot` into `ui/` (removes `gameplay/`'s camera include)
- [ ] `Scores` interface and `SaveGame` in `save/`; `Match` stops including `ui/highScore.h`
- [ ] `ActorFactory` shared by `LevelLoader` and the level builder
- [ ] `GameMode` / `GameState` out of `Match` when rules become editable
- [ ] Update the level-format comment in `levelLoader.h` (it still shows the old `blackhole` line)
- [ ] Sounds by id, from a table
- [ ] Multi-hole classic games: from hole 2, the lowest stroke total goes first (ties random)

## Project practices checklist

- [ ] Remove generated files from git: `.vs/`, `x64/`, build output. Fix `.gitignore` so they stay out.
- [ ] One build script that works on every machine (CMake is the usual choice)
- [ ] Includes match the real file names exactly, so it builds on Linux
- [ ] One short branch per feature, merged by pull request after a teammate reviews it
- [ ] A shared `.clang-format` so everyone's code is laid out the same way
- [ ] Automated tests that run a `Match` with no window
- [ ] A `README.md` that says how to build and run
