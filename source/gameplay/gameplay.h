#pragma once

#include "gameplay/level.h"
#include "gameplay/ball.h"
#include "gameplay/shot.h"
#include "gameplay/bullet.h"
#include "effects/trail.h"
#include "effects/particles.h"
#include "core/input.h"

// Plays one level: aim, shoot, and the win/lose rules.
//   Win:  the ball touches the hole.
//   Lose: the ball leaves the start zone and comes back into it,
//         or a turret's bullet hits it.
//   R:    restart the attempt at any time.
// ScreenManager owns one of these and calls Start() when a level is picked.
class Gameplay
{
public:
    Gameplay();

    void Start(int levelNumber);   // Load a level and reset attempts
    void Update();
    void Draw() const;

    bool BackRequested();          // True once after the player asks to go back to the menu

private:
    enum class State { Aiming, Moving, Won, Lost };

    void Restart();                // Put the ball back for another attempt
    void SimulateStep(float dt);   // one fixed step of a moving ball (physics, turrets, rules)

    int   m_levelNumber = 1;
    Level m_level;                 // Must come before m_ball (the ball starts at the level's start)
    Ball  m_ball;
    Shot  m_shot;
    Input m_input;

    Trail     m_trail;                          // tail behind the ball
    Particles m_particles;                      // burst on win / hit
    Bullets   m_bullets{ BulletSpeed };         // turret bullets

    State m_state = State::Aiming;
    int   m_attempts = 0;
    bool  m_backRequested = false;
    const char* m_lostMessage = "";             // why the attempt ended
    bool  m_ballDestroyed = false;              // hit by a bullet

    float m_shotTime = 0.0f;                    // seconds since the shot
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