#pragma once

#include "level.h"
#include "actors/ball.h"
#include "actors/bullet.h"
#include "core/event.h"

#include <vector>

class HighScores;

// Advances one game of golf and announces what happened.
// It never reads input, the clock or the window: the play screen feeds it time and shots.
// A new Match is made every time a level starts or restarts.
//   Stroke:  every shot counts one stroke (fewer is better).
//   Stop:    friction stops the ball -> aim again from where it rests.
//   Hit:     a turret's bullet hits the ball -> +1 stroke, back to where the shot was taken.
//   Win:     the ball touches the hole -> the strokes are saved as the level's best (if better).
class Match
{
public:
    Match(int levelNumber, HighScores& scores);

    // The match always advances in steps of exactly this long, so a shot always plays out the same
    static constexpr float FixedStep = 1.0f / 60.0f;

    void Step();                                       // advance by one FixedStep
    void LaunchBall(Vector2 direction, float power);   // the only way the ball gets launched

    void AddListener(EventListener& listener) { m_listeners.push_back(&listener); }
    void DeliverEvents();   // hand everything that happened to the listeners, then clear it

    // Read-only views, for the screen
    bool CanShoot() const { return m_state == State::Aiming; }
    bool IsWon() const { return m_state == State::Won; }
    bool IsNewBest() const { return m_newBest; }
    int  GetLevelNumber() const { return m_levelNumber; }
    int  GetStrokes() const { return m_strokes; }
    const Level& GetLevel() const { return m_level; }
    const Ball& GetBall() const { return m_ball; }
    const Bullets& GetBullets() const { return m_bullets; }

private:
    enum class State { Aiming, Moving, Won };

    void AdvancePhysics(float dt);   // obstacles always move; the ball moves while a shot is in play
    void FireTurrets(float dt);      // turrets fire on a schedule counted from the shot
    void MoveBullets(float dt);      // bullets fly, and stop at obstacles
    void CheckRules();               // win, turret hit, ball stopped

    void PlaceBall(Vector2 position);   // put the ball down, stopped, ready to aim
    void Emit(EventType type, Vector2 position = { 0, 0 }, float strength = 0.0f);

    // Order matters: members are created top to bottom, and the ball starts at the level's tee
    HighScores& m_scores;          // TEMP: saving a win moves to GameMode later
    int     m_levelNumber;
    Level   m_level;
    Ball    m_ball;
    Bullets m_bullets{ BulletSpeed };

    State m_state = State::Aiming;
    int   m_strokes = 0;
    bool  m_newBest = false;                // the win beat the saved best
    Vector2 m_shotStart = { 0, 0 };         // where the current shot was taken (for the penalty)

    float m_levelTime = 0.0f;               // seconds since the level started (moves the obstacles)
    float m_shotTime = 0.0f;                // seconds since the shot
    float m_nextFire = 0.0f;                // when turrets fire next

    std::vector<Event>          m_events;      // what happened since the last delivery
    std::vector<EventListener*> m_listeners;   // who wants to know (not owned)

    static constexpr float MaxShotSpeed = 1600.0f;   // ball speed at 100% power, pixels/second

    // turret timing, counted from the moment of the shot (these values were used to test level 1)
    static constexpr float FirstShotDelay = 0.8f;    // seconds before the first bullet
    static constexpr float FireInterval = 1.2f;      // seconds between bullets
    static constexpr float BulletSpeed = 500.0f;     // pixels per second
};