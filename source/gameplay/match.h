#pragma once

#include "gameplay/level.h"
#include "core/event.h"
#include "physics/physics.h"

#include <vector>
#include <optional>

// forward declarations
class Ball;
class HighScores;

// one sentence: a match plays a simulation of the golf game


// Plays one game of golf on one level: it owns the level (the ground and its actors),
// advances it one fixed step at a time, applies the rules, and announces what happened.
// It never reads input, the clock or the window: the play screen feeds it time and shots.
// A new Match is made every time a level starts or restarts.
//   Stroke:  every shot counts one stroke (fewer is better).
//   Classic: players take turns; a turn ends once every ball is still.
//   Chaos:   everyone plays at once; you can shoot whenever your own ball is still.
//   Bullet:  a bullet hits a ball during its own shot -> +1 stroke, back to where it was shot from.
//   Black hole: a ball is swallowed -> back to its start (+1 stroke if it was during its own shot).
//   Win:     every ball is in the hole. With one player, the strokes are saved as the level's best (if better).
class Match
{
public:

    // How the players share the course
    enum class Mode
    {
        Classic,   // take turns; one player shoots, everyone waits until every ball is still
        Chaos,     // everyone plays at once; you can shoot whenever your own ball is still
    };

    Match(int levelNumber, int playerCount, Mode mode, HighScores& scores);

    Match(const Match&) = delete;              // the match owns its actors
    Match& operator=(const Match&) = delete;

    void Update(float frameTime);                      // move time forward (runs as many fixed steps as fit)
    
    // The only way a ball gets launched. strike: where the cue hits, as a fraction of the ball's
        // radius, seen from behind the cue (x: + right, y: + high)
    void LaunchBall(int player, Vector2 direction, float power, Vector2 strike);

    void AddListener(EventListener& listener) { m_listeners.push_back(&listener); }   // not owned

    // Read-only views, for the screen
    bool CanShoot(int player) const;                      // may this player take a shot right now?
    bool CanShoot() const { return CanShoot(m_current); } // the current player (classic's turn; player 1 in chaos)
    Mode GetMode() const { return m_mode; }
    bool IsWon() const { return m_state == State::Won; }
    bool IsNewBest() const { return m_newBest; }
    int  GetLevelNumber() const { return m_levelNumber; }
    int  GetPlayerCount() const { return (int)m_players.size(); }
    int  GetCurrentPlayer() const { return m_current; }
    int  GetStrokes() const { return Current().strokes; }
    const Ball& GetBall() const { return *Current().ball; }
    Rectangle   GetBounds() const { return m_level.GetBounds(); }   // the level's area, for the camera
    const Hills& GetHills() const { return m_level.GetHills(); }    // for the ground shading
    const Level& GetLevel() const { return m_level; }                        // the ground and actors, for the screen to draw
    bool IsSunk(int player) const { return m_players[player].finished; }     // that player's ball is in the hole
    //overloading
    int  GetStrokes(int player) const { return m_players[player].strokes; }   // any player's (0 = player 1)
    const Ball& GetBall(int player) const { return *m_players[player].ball; }
    

private:
    enum class State { Aiming, Moving, Won };

    // One player's part of the match
    struct PlayerState
    {
        Ball* ball = nullptr;          // one of the level's actors
        int     strokes = 0;
        Vector2 shotStart = { 0, 0 };    // where their last shot was taken (for the bullet penalty)
        Vector2 start = { 0, 0 };        // where this ball starts the hole (the tee, or near it in chaos); a black hole sends it back here
        bool    finished = false;        // their ball is in the hole
        bool    ghost = false;           // passes through other balls (it was placed on top of one)
    };

    PlayerState& Current() { return m_players[m_current]; }
    const PlayerState& Current() const { return m_players[m_current]; }
    PlayerState* FindPlayer(const Actor* actor);   // whose ball this is (nullptr if it isn't a ball)

    // Setting up physics
    void AddEdgeWalls();   // the level's border, so the ball bounces off it
    void AddBodies();      // a body for every actor that asks for one (GetCollision)

    // One fixed step, and its parts in order
    void Step();
    void TickActors();         // actors move themselves and announce things
    void StepPhysics();        // bodies move; what they hit is announced
    void Deliver();            // hand out every waiting event: the rules first, then actors, then listeners
    void RemoveDestroyed();    // and anything that has left the level

    void Publish(const Event& event) { m_pending.push_back(event); }   // waits for Deliver
    void ApplyRules(const Event& event);   // what something that happened means for the match
    void EndShotIfAllStill();              // back to aiming once nothing is rolling
    void Settle();                         // after the shooter's ball stops, the others get SettleTime, then stop where they are

    // The ball (its body and the Ball actor are always changed together)
    void PushBall(Ball& ball);                  // the ground and pulls act on it for one step
    void SetBallVelocity(Ball& ball, Vector2 velocity);
    void StopBall(Ball& ball);                            // out of play, at rest where it is
    void PlaceBall(PlayerState& player, Vector2 position);   // out of play, at rest here (a ghost if it lands on a ball)

    // The ghost rule: a ball placed on top of another passes through balls until it overlaps none
    // (two solid balls on top of each other would be shoved apart by Box2D)
    bool OverlapsAnotherBall(const PlayerState& player) const;
    void SetGhost(PlayerState& player, bool ghost);
    void UpdateGhosts();   // a ghost that overlaps nobody becomes solid

    void NextTurn();       // the next player in order whose ball isn't in the hole

    HighScores& m_scores;
    int m_levelNumber;
    Mode m_mode;

    Physics m_physics;        // the actors' bodies (before m_level, so it's destroyed after the actors)
    Level   m_level;          // the ground and every actor on it

    std::vector<PlayerState> m_players;
    int     m_current = 0;                 // whose turn it is (an index into m_players)

    State   m_state = State::Aiming;
    std::optional<float> m_settling;       // seconds since the shooter's ball stopped while others still rolled (empty: not waiting)
    bool    m_newBest = false;             // the win beat the saved best

    float m_unsimulated = 0.0f;                // time Update was given that isn't a full step yet

    std::vector<Event> m_pending;              // announced, not delivered yet
    std::vector<EventListener*> m_listeners;   // outside the match: effects, HUD, audio

    // The match always advances in steps of exactly this long, so a shot always plays out the same
    static constexpr float FixedStep = 1.0f / 60.0f;

    static constexpr int   MaxPlayers = 4;           // one per gamepad
    static constexpr float MaxShotSpeed = 2400.0f;   // ball speed at 100% power (centre hit), pixels/second
    static constexpr float EdgeThickness = 100.0f;   // the invisible walls around the level, pixels
    static constexpr float SlopeStrength = 500.0f;   // how hard a slope of 1 (45 degrees) pushes the ball, pixels/second per second
    static constexpr uint64_t BallLayer = 2;         // the collision layer every ball is on (physics' DefaultLayer is 1)
    static constexpr float SettleTime = 2.0f;        // seconds other balls may keep rolling after the shooter's has stopped
};