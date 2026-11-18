#pragma once

#include "gameplay/level.h"
#include "core/event.h"

#include <vector>

class Ball;
class HighScores;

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

    // The match always advances in steps of exactly this long, so a shot always plays out the same
    static constexpr float FixedStep = 1.0f / 60.0f;

    void Step();                                       // advance by one FixedStep
    void LaunchBall(Vector2 direction, float power);   // the only way the ball gets launched
    void Draw() const;   // the ground and every actor except the ball (the screen draws the ball over the cue)

    void AddListener(EventListener& listener) { m_listeners.push_back(&listener); }   // not owned

    // Read-only views, for the screen
    bool CanShoot() const { return m_state == State::Aiming; }
    bool IsWon() const { return m_state == State::Won; }
    bool IsNewBest() const { return m_newBest; }
    int  GetLevelNumber() const { return m_levelNumber; }
    int  GetStrokes() const { return m_strokes; }
    const Ball& GetBall() const { return *m_ball; }
    Rectangle   GetBounds() const { return m_level.GetBounds(); }   // the level's area, for the camera

private:
    enum class State { Aiming, Moving, Won };

    // The parts of one step, in order
    void TickActors();
    void ApplyGroundFriction();
    void MoveBall();          // TEMP: until Box2D
    void CheckBulletHits();   // TEMP: until Box2D
    void CheckBallStopped();
    void Deliver();           // hand out every waiting event: the rules first, then actors, then listeners
    void RemoveDestroyed();   // and anything that has left the level

    void Publish(const Event& event) { m_pending.push_back(event); }   // waits for Deliver
    void ApplyRules(const Event& event);   // what something that happened means for the match

    // The ball
    void StopBall();                     // out of play, at rest where it is
    void PlaceBall(Vector2 position);    // out of play, at rest here

    HighScores& m_scores;
    int m_levelNumber;

    Level m_level;            // the ground and every actor on it
    Ball* m_ball = nullptr;   // one of the level's actors

    State   m_state = State::Aiming;
    int     m_strokes = 0;
    bool    m_newBest = false;             // the win beat the saved best
    Vector2 m_shotStart = { 0, 0 };        // where the current shot was taken (for the penalty)

    std::vector<Event> m_pending;              // announced, not delivered yet
    std::vector<EventListener*> m_listeners;   // outside the match: effects, HUD, audio

    static constexpr float MaxShotSpeed = 1600.0f;   // ball speed at 100% power, pixels/second
    static constexpr float StopSpeed = 1.0f;         // slower than this counts as stopped, pixels/second
};