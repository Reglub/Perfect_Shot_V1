#pragma once

#include "gameplay/level.h"
#include "core/event.h"
#include "physics/physics.h"

#include <vector>

// forward declarations
class Ball;
class HighScores;

// one sentence: a match plays a simulation of the golf game


// Plays one game of golf on one level: it owns the level (the ground and its actors),
// advances it one fixed step at a time, applies the rules, and announces what happened.
// It never reads input, the clock or the window: the play screen feeds it time and shots.
// A new Match is made every time a level starts or restarts.
//   Stroke:  every shot counts one stroke (fewer is better).
//   Stop:    friction stops the ball -> aim again from where it rests.
//   Hit:     a turret's bullet hits the ball -> +1 stroke, back to where the shot was taken.
//   Win:     the ball drops into the hole -> the strokes are saved as the level's best (if better).
class Match
{
public:
    Match(int levelNumber, HighScores& scores);

    Match(const Match&) = delete;              // the match owns its actors
    Match& operator=(const Match&) = delete;

    void Update(float frameTime);                      // move time forward (runs as many fixed steps as fit)
    
    // The only way the ball gets launched. strike: where the cue hits, as a fraction of the ball's
    // radius, seen from behind the cue (x: + right, y: + high)
    void LaunchBall(Vector2 direction, float power, Vector2 strike);
   
    void DrawGround() const;   // the surfaces and the tee
    void DrawActors() const;   // every actor except the ball (the screen draws the ball over the cue)

    void AddListener(EventListener& listener) { m_listeners.push_back(&listener); }   // not owned

    // Read-only views, for the screen
    bool CanShoot() const { return m_state == State::Aiming; }
    bool IsWon() const { return m_state == State::Won; }
    bool IsNewBest() const { return m_newBest; }
    int  GetLevelNumber() const { return m_levelNumber; }
    int  GetStrokes() const { return m_strokes; }
    const Ball& GetBall() const { return *m_ball; }
    Rectangle   GetBounds() const { return m_level.GetBounds(); }   // the level's area, for the camera
    const Hills& GetHills() const { return m_level.GetHills(); }    // for the ground shading

private:
    enum class State { Aiming, Moving, Won };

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

    // The ball (its body and the Ball actor are always changed together)
    void SetBallVelocity(Vector2 velocity);
    void StopBall();                     // out of play, at rest where it is
    void PlaceBall(Vector2 position);    // out of play, at rest here

    HighScores& m_scores;
    int m_levelNumber;

    Physics m_physics;        // the actors' bodies (before m_level, so it's destroyed after the actors)
    Level   m_level;          // the ground and every actor on it
    Ball* m_ball = nullptr; // one of the level's actors

    State   m_state = State::Aiming;
    int     m_strokes = 0;
    bool    m_newBest = false;             // the win beat the saved best
    Vector2 m_shotStart = { 0, 0 };        // where the current shot was taken (for the penalty)

    float m_unsimulated = 0.0f;                // time Update was given that isn't a full step yet

    std::vector<Event> m_pending;              // announced, not delivered yet
    std::vector<EventListener*> m_listeners;   // outside the match: effects, HUD, audio

    // The match always advances in steps of exactly this long, so a shot always plays out the same
    static constexpr float FixedStep = 1.0f / 60.0f;

    static constexpr float MaxShotSpeed = 2400.0f;   // ball speed at 100% power (centre hit), pixels/second
    static constexpr float EdgeThickness = 100.0f;   // the invisible walls around the level, pixels
    static constexpr float SlopeStrength = 500.0f;   // how hard a slope of 1 (45 degrees) pushes the ball, pixels/second per second
};