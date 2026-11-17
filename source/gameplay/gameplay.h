#pragma once

#include "gameplay/level.h"
#include "gameplay/ball.h"
#include "gameplay/shot.h"
#include "gameplay/bullet.h"
#include "effects/trail.h"
#include "effects/particles.h"
#include "core/input.h"
#include "core/event.h"

#include <vector>

// forward declaration for faster build
class HighScores;

// Plays one level of Pool Golf: aim, shoot, and the rules.
//   Stroke:  every shot counts one stroke (the score: fewer is better).
//   Stop:    friction stops the ball -> aim again from where it rests.
//   Hit:     a turret's bullet hits the ball -> +1 penalty stroke, and the ball goes back
//            to where that shot was taken (like a water hazard in golf).
//   Win:     the ball touches the hole -> the strokes are saved as the level's best (if better).
//   R:       restart the level from stroke 0.
// ScreenManager owns one of these and calls Start() when a level is picked.
class Gameplay
{
public:
    explicit Gameplay(HighScores& scores);   // needs the scores to save a win

    void Start(int levelNumber);   // Load a level and reset strokes
    void Update();
    void Draw() const;

    bool BackRequested();          // True once after the player asks to go back to the menu

    void AddListener(EventListener& listener) { m_listeners.push_back(&listener); }

private:
    enum class State { Aiming, Moving, Won };

    void PlaceBall(Vector2 position);   // put the ball down, stopped, ready to aim

    void SimulateStep(float dt);     // one fixed step of the simulation: runs the phases below in order
    void AdvancePhysics(float dt);   // obstacles always move; the ball moves while a shot is in play
    void FireTurrets(float dt);      // turrets fire on a schedule counted from the shot
    void MoveBullets(float dt);      // bullets fly, and stop at obstacles
    void CheckRules();               // win, turret hit, ball stopped

    void Emit(EventType type, Vector2 position = { 0, 0 }, float strength = 0.0f);   // record an event
    void DeliverEvents();                    // hand this frame's events to everyone, then clear them
    void ReactToEvent(const Event& event);   // TEMP: particles and messages, until Effects and HUD exist

    void LaunchBall(Vector2 direction, float power);   // the only way the ball gets launched

    static constexpr float MaxShotSpeed = 1600.0f;     // ball speed at 100% power, pixels/second

    std::vector<Event>          m_events;      // what happened since the last delivery
    std::vector<EventListener*> m_listeners;   // who wants to know (not owned)

    HighScores& m_scores;          // shared with the menu (owned by Game)


    int   m_levelNumber = 1;
    Level m_level;                 // Must come before m_ball (the ball starts at the level's start)
    Ball  m_ball;
    Shot  m_shot;
    Input m_input;

    Trail     m_trail;                          // tail behind the ball
    Particles m_particles;                      // burst on win / hit
    Bullets   m_bullets{ BulletSpeed };         // turret bullets

    State m_state = State::Aiming;
    int   m_strokes = 0;
    bool  m_backRequested = false;

    Vector2 m_shotStart = { 0, 0 };             // where the current shot was taken (for the penalty)
    bool  m_newBest = false;                    // the win beat the saved best

    // a short message on screen (e.g. after a penalty), shown for MessageTime seconds
    const char* m_message = "";
    float m_messageTimer = 0.0f;
    static constexpr float MessageTime = 2.0f;

    float m_shotTime = 0.0f;                    // seconds since the shot
    float m_levelTime = 0.0f;                   // seconds since the level started (moves the obstacles)
    float m_nextFire = 0.0f;                    // when turrets fire next

    static constexpr float MaxFrameTime = 0.05f;   // Avoid big jumps after a hitch

    // fixed timestep. The physics always advances in steps of exactly 1/60 s,
    // however long each frame takes, so the same shot always plays out exactly the same.
    // m_accumulator holds frame time that hasn't been simulated yet.
    static constexpr float FixedStep = 1.0f / 60.0f;
    float m_accumulator = 0.0f;

    // turret timing, counted from the moment of the shot, so the same shot
    // always plays out the same way (these values were used to test level 1)
    static constexpr float FirstShotDelay = 0.8f;    // Seconds before the first bullet
    static constexpr float FireInterval = 1.2f;    // Seconds between bullets
    static constexpr float BulletSpeed = 500.0f;  // Pixels per second
};