# Pool Golf (Perfect Shot): Architecture Rules

This page describes the **target** design. The code does not fully match it yet; the
checklists at the bottom track what is left. Every change, written by a person or by
an AI, must follow these rules. If a rule blocks you, change the rule here first, in
its own commit, and tell the team.

The design is built for what is planned: a camera, many levels, a level builder, more
screens (leaderboards, lobbies), more hazards, sloped ground from signed distance
fields, Box2D collisions with curved course edges, and turn-based multiplayer (one
machine first, online later).

**Naming.** Where a class plays the same role as an Unreal Engine class, it takes the
Unreal name (`Actor`, `GameMode`, `PlayerController`, `HUD`). We do not copy Unreal's
letter prefixes (`AActor`, `UWorld`), its deep inheritance, or ticking on everything.
If you borrow a name, follow the role that goes with it.

**The one-sentence test.** Every class must be describable in one sentence without
"and". The class list below gives that sentence for each. A class that coordinates
others may own many parts, but must contain no maths, timers or game rules itself.

## 1. Layers: who may include whom

| Folder | Job | May include | Must never |
|---|---|---|---|
| `physics/` | Wraps Box2D: shapes in, hits out | Box2D, raylib maths, std | Include any other project folder |
| `gameplay/` | The match, the world, its actors, the rules | `physics/` (our headers only), `core/config.h`, `core/event.h` | Include `ui/`, `audio/`, `effects/`, `screens/`, `save/` or Box2D; call raylib input, window or clock functions |
| `ui/`, `audio/`, `effects/` | Show and play what happened | `gameplay/` (read only), `core/` | Change gameplay state |
| `save/` | Store and read scores | std | Include gameplay or UI |
| `screens/` | One screen per thing the player can be doing | Everything | Contain game rules or maths |
| `core/` | Main loop, screen stack, input, config, camera | raylib, std; `GameInstance` alone may include other folders to create what it owns | Contain game rules |

**Only files in `physics/` may include Box2D.** Everything else uses our own types:
`CollisionShape` (circle, box, polygon or chain), `Body` and `HitResult`. Physics does
not know what a ball, bullet or obstacle is.

## 2. Every fact lives in one place

- Sizes, scale and pixels-per-metre: `core/config.h` only. No `1600`, `900`, `1920`,
  `1080` or `1.2` anywhere else.
- Number of levels: asked from `LevelLoader`. Menus never hold their own count.
- A table indexed by an enum has a `Count` entry in the enum and a `static_assert`
  that the table has `Count` rows.
- A value that may be missing is `std::optional`, not `0` or `-1`. Best score and
  "level unlocked" are stored as two separate things.
- Tuning numbers sit with the thing they tune: turret timing in `Turret`.

## 3. World units and screen pixels are different

- Gameplay works in world units only. Box2D works in metres; the conversion happens
  inside `physics/` using the one scale in `config.h`.
- `PlayerCamera` belongs to the screen that draws the world. The world never sees it.
- The mouse reaches gameplay through `Input`, already converted to world units.
- Things leave the world at the level bounds, not at the screen edge.

## 4. Tick changes state; Draw only reads it

- `Draw() const` means it. No `mutable` members.
- raygui draws and handles clicks in one call, so screens that use it get a
  non-const `Gui()` function, called in the draw phase. It is the only place allowed
  to both draw and change state.

## 5. Commands in, events out

The world is changed only by commands and reports only through events.

```cpp
struct LaunchBall { int player; float angle; Vector2 strike; float power; };
enum class EventType { ShotFired, BallHitWall, BallHitByBullet, BallInHole,
                       BallStopped, TurretFired };
struct Event { EventType type; int player; Vector2 position; float strength; };
```

- **Commands** are small data structs. `PlayerController` reads input and produces
  one `LaunchBall`; the play screen passes it to `Match::Apply`. A computer opponent
  would be an `AIController` producing the same command. The level builder uses
  commands too (`PlaceActor`, `RemoveActor`), which gives it undo.
- **Events** are recorded by `World::Tick(dt)`. The world never calls audio,
  particles, score or UI.
- **Listeners** implement one interface. `Match` holds the list and, after each
  tick, hands every event to every listener, in list order (`GameMode` first).

```cpp
class EventListener
{
public:
    virtual ~EventListener() = default;
    virtual void OnEvent(const Event& event) = 0;
};
```

- Events are delivered after the tick, never during it, so a listener may safely
  change the world (for example, `GameMode` putting a ball back after a penalty).
- No `SomethingRequested()` functions that are polled and cleared.

## 6. The match is a pure simulation

- One simulation path: the fixed 1/60 s tick always runs. The match state (aiming,
  moving, won) only decides whether the player may give input.
- Code in `gameplay/` uses no raylib input, no window size, no real clock, and no
  random numbers except from a seeded generator the world owns.
- A `Match` must be able to run with no window open. This is what makes tests,
  replays, the builder's test-play and online play possible.

```cpp
void World::Tick(float dt)
{
    for (auto& actor : m_actors) actor->Tick(dt, *this);  // obstacles move, turrets aim and fire
    ApplyGroundForces(dt);                                // friction and slope from Landscape
    m_physics.Step(dt);                                   // Box2D moves bodies, reports hits
    HandleHits();                                         // hits become events
    RemoveDead();
}
```

If a phase grows past about 20 lines, split it. Nothing else goes in the tick.

## 7. Rules, state and players

Following Unreal, the rules are three classes:

- `GameMode` decides what each event means for the match: a penalty, a win, whose
  turn is next. It is the first event listener.
- `GameState` holds the match's shared facts: whose turn it is, whether it is over.
- `PlayerState` holds one player's facts: strokes and result. One per player.

`HUD` reads `GameState` and `PlayerState`; it does not work out strokes itself. The
world only knows that there may be more than one ball.

## 8. New content is added, not edited in

Everything placed in a level is an `Actor`:

```cpp
class Actor
{
public:
    virtual ~Actor() = default;
    virtual void Tick(float dt, World& world) {}
    virtual void Draw() const = 0;
    virtual const CollisionShape* GetCollision() const { return nullptr; }
    virtual void OnHit(World& world, const HitResult& hit) {}      // blocked by something
    virtual void OnOverlap(World& world, Actor& other) {}          // touched without blocking
};
```

Each actor type registers itself in `ActorFactory` with a name, a "create from data"
function and a "write to data" function. `LevelLoader` and the level builder both use
the factory; the world creates actors through `World::SpawnActor`.

Adding an obstacle, hazard or pickup should touch exactly:

1. One new `.h`/`.cpp` pair in `gameplay/`, including its factory entry.
2. Level data.

If you need to edit `physics/`, `World`, the loader, the builder or a screen to add an
object, stop: the design is missing something. Fix the design first.

The same goes for the rest:

- **Screens** implement `Screen` (`Tick`, `Draw`, `Gui`) and live on `ScreenStack`.
  `Tick` returns a `ScreenRequest`: stay, push, pop or replace. Only the top screen
  ticks; screens under a see-through one are still drawn.
- **Ground** is read through the `Landscape` interface: the `PhysicalMaterial`
  (friction) and the slope at a point. Two parts answer together, not as
  alternatives: `SurfaceZones` gives the friction, and `Hills` gives the height and
  slope from shapes measured with signed distances (a distance field).
- **Course edges and obstacles** are collision shapes handed to physics. Hills are
  for the ground only; they never duplicate an edge.
- **Hills are drawn** by `GroundShading` in `effects/`: built once per level from the
  hills' slopes, lit from one fixed direction, with contour lines. Gameplay never
  makes textures, so a `Match` still runs with no window.
- **Scores** are reached through the `Scores` interface: `SaveGame` (a local file)
  now, `OnlineScores` later.
- **Sounds** are played by id (`audio.Play(SoundId::Hit, volume)`), from a table.
- **Levels** are data files in `assets/levels/`. `LevelLoader` converts between a
  file and a `LevelData` struct (the actors to place, the ground, the tee, the
  bounds). A `World` is built from a `LevelData` through `ActorFactory`. The level
  builder edits a `LevelData` and builds a `World` from it to test-play.

Only add an interface where there will be two implementations. Keep hierarchies one
level deep: every object derives straight from `Actor`. If you ever want a class like
`MovingRotatingTurret`, that is the signal to move to components instead.

## 9. Lifetimes match meaning

- Starting or restarting a level builds a new `Match`. There are no `Start()` or
  `Reset()` functions that set fields back by hand.
- An object is fully usable as soon as its constructor finishes.
- Every object has one owner (a plain member or a `std::unique_ptr`). Everyone else
  holds a reference or pointer and must not outlive the owner.

## 10. Comments

- A comment says what the code does now. Remove "will be added later" once it is.
- Keep the "From raylib: <example name>" notes.

## Class list

"From X" means an existing class renamed or cut down. "Later" is planned but not part
of the refactor.

### `core/`

| Class | One sentence | Status |
|---|---|---|
| `GameInstance` | Runs the main loop until the player quits. | from `Game` |
| `Window` | Opens and closes the window. | exists |
| `Config` | Holds every size and scale in one place. | new |
| `Input` | Turns keys and the mouse into named actions and world positions. | exists, grows |
| `ScreenStack` | Keeps the open screens and ticks the top one. | from `ScreenManager` |
| `Screen` (interface) | Promises `Tick`, `Draw` and `Gui`. | new |
| `StepClock` | Turns frame time into a count of fixed ticks. | new |
| `PlayerCamera` | Decides which part of the world is visible. | new |
| `EventListener` (interface) | Promises `OnEvent`. | new |

### `screens/`

| Class | One sentence | Status |
|---|---|---|
| `MenuScreen` | Lets the player pick a level and settings. | from `MainMenu` |
| `PlayScreen` | Shows one match on screen and feeds it the player's input. | from `Gameplay` |
| `ExitPromptScreen` | Asks the player to confirm quitting. | from `ExitPrompt` |
| `LobbyScreen` | Sets up a multiplayer game. | later |
| `LeaderboardScreen` | Shows rankings. | later |
| `BuilderScreen` | Lets the player edit a level. | later |

### `gameplay/`

| Class | One sentence | Status |
|---|---|---|
| `Match` | Advances one game of golf and announces what happened. | new |
| `World` | Holds everything in a level and simulates one tick. | from `Level` |
| `GameMode` | Decides what each event means for the match. | from `Gameplay` |
| `GameState` | Holds whose turn it is and whether the match is over. | from `Gameplay` |
| `PlayerState` | Holds one player's strokes and result. | new |
| `PlayerController` | Turns one player's input into a launch command. | from `Shot` |
| `Actor` (interface) | Promises `Tick`, `Draw` and a collision shape. | new |
| `Ball` | Is the actor the player hits. | exists |
| `Bullet` | Flies straight until it hits something. | from `Bullets` |
| `Obstacle` | Blocks the ball, optionally moving or spinning. | exists |
| `Turret` | Aims at the ball and fires on a timer. | exists, gains timing |
| `Hole` | Detects the ball arriving. | from `Level` |
| `Landscape` (interface) | Answers "what is the ground like at this point?" | new |
| `SurfaceZones` | Answers that from felt, ice and sand patches. | from `Surface` |
| `Hills` | Answers how high and how steep the ground is, from signed distance shapes. | new |
| `LevelLoader` | Converts between a level file and a `LevelData`. | from `LevelList` |
| `ActorFactory` | Maps an actor name to the code that creates it. | new |

### `physics/`

| Class | One sentence | Status |
|---|---|---|
| `Physics` | Moves bodies and reports hits, using Box2D. | rewritten |

### `ui/`, `effects/`, `audio/`, `save/`

| Class | Folder | One sentence | Status |
|---|---|---|---|
| `HUD` | `ui/` | Shows the match's text and messages. | from `Gameplay` |
| `CueView` | `ui/` | Draws the cue, aim line and strike picture. | from `Cue` and `Shot` |
| `Theme` | `ui/` | Supplies the UI colours. | exists |
| `Effects` | `effects/` | Shows the trail and bursts for what happened. | new |
| `Trail` | `effects/` | Draws a fading line behind the ball. | exists |
| `Particles` | `effects/` | Draws short bursts of dots. | exists |
| `GroundShading` | `effects/` | Draws the hills as light and shade over the ground. | new |
| `Audio` | `audio/` | Plays sounds and music by id. | exists |
| `Scores` (interface) | `save/` | Promises saving and reading best scores. | new |
| `SaveGame` | `save/` | Keeps scores in a local text file. | from `HighScores` |
| `OnlineScores` | `save/` | Keeps scores on a server. | later |

### Plain data (structs, no behaviour)

`Event`, the commands (`LaunchBall`, `PlaceActor`, `RemoveActor`), `ScreenRequest`,
`CollisionShape`, `Body`, `HitResult`, `PhysicalMaterial`, `LevelData`, `ActorData`.

### Who listens to events

`GameMode`, `HUD`, `Effects` and `Audio` implement `EventListener`. Each is created by
its owner (below) and added to the match's listener list by the play screen.

### Who owns what

- `GameInstance` owns `Window`, `Input`, `Audio`, the `Scores` implementation and
  `ScreenStack`.
- `ScreenStack` owns the screens.
- `PlayScreen` owns `PlayerCamera`, `StepClock`, `PlayerController`, `CueView`,
  `HUD`, `Effects`, `GroundShading` and one `Match`.
- `Match` owns `World`, `GameMode` and the list of listeners (pointers, not owned).
- `GameMode` owns `GameState` and the `PlayerState`s.
- `World` owns the actors, the `Landscape` and `Physics`.

## Not built until needed

Networking code, a full entity-component system, a custom UI framework. The seams
above are enough to add them later without a redesign.

## Working with AI

1. Paste this whole page at the start of every session.
2. Before any code, make it list the files it will create and the files it will edit.
   Compare that list with rule 8.
3. Reject shortcuts: a new flag passed up through two classes, an include that
   breaks the table in rule 1, a number that already exists in `config.h`.
4. One change per commit, and the game must run after each one.

## Refactor checklist (in order)

Refactor in small steps with the game working after each. Do not rewrite from scratch.

- [ ] `core/config.h` for sizes and scale; remove the hardcoded numbers
- [ ] The fixed tick always runs; delete the `if (m_state != State::Moving)` paths
- [ ] Split the tick into the phases in rule 6
- [ ] Event list and `EventListener`; move sound, particles, messages and score out of the tick
- [ ] `LaunchBall` command; `Shot` becomes `PlayerController` and stops touching the ball
- [ ] `GameMode`, `GameState`, `PlayerState` out of `Gameplay`
- [ ] `CollisionShape`, `Body`, `HitResult` in `physics/`; remove its gameplay includes
- [ ] Box2D behind `physics/`; delete the hand-written collision code
- [ ] `Actor` interface and `ActorFactory`; obstacles, turrets, bullets and the hole become actors in `World`
- [ ] `Landscape` interface with `SurfaceZones` as the first implementation
- [ ] `Match` and `StepClock`; a new `Match` per level; delete `Gameplay::Start`
- [ ] Mouse through `Input` in world units; `PlayerCamera`
- [ ] `Screen` interface, `ScreenStack`, `ScreenRequest`, `screens/` folder; remove the `Requested()` flags and `mutable`
- [ ] `HUD` and `CueView` in `ui/`
- [ ] `Scores` interface and `SaveGame` in `save/`: `std::optional` best, separate unlock list
- [ ] Sounds by id; levels as data files

## Project practices checklist

These are standard in industry and missing from the repo today.

- [ ] Remove generated files from git: `vcpkg_installed/`, `.vs/`, build output. Fix `.gitignore` so they stay out.
- [ ] One build script that works on every machine (CMake is the usual choice)
- [ ] Includes match the real file names exactly (`ui/exitPrompt.h`, not `ui/exitprompt.h`) so it builds on Linux
- [ ] One short branch per feature, merged by pull request after a teammate reviews it
- [ ] A shared `.clang-format` so everyone's code is laid out the same way
- [ ] Automated tests that run a `Match` with no window
- [ ] A `README.md` that says how to build and run
- [ ] Delete code nothing uses (`InputBox` on the Michael_B branch)
