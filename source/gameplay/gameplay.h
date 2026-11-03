#pragma once

#include "gameplay/level.h"
#include "gameplay/puck.h"
#include "gameplay/shot.h"
#include "gameplay/bullet.h"
#include "effects/trail.h"
#include "effects/particles.h"
#include "core/input.h"

// Plays one level: aim, shoot, and the win/lose rules.
//   Win:  the puck touches the hole.
//   Lose: the puck leaves the start zone and comes back into it,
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
    bool LevelCompleted();         // True once, on the frame the level is beaten
    int  GetLevelNumber() const { return m_levelNumber; }   // Which level is being played
    int  GetAttempts() const { return m_attempts; }         // Shots taken, used as the score

private:
    enum class State { Aiming, Moving, Won, Lost };

    void Restart();                // Put the puck back for another attempt

    int   m_levelNumber = 1;
    Level m_level;                 // Must come before m_puck (the puck starts at the level's start)
    Puck  m_puck;
    Shot  m_shot;
    Input m_input;

    Trail     m_trail;                          // tail behind the puck
    Particles m_particles;                      // burst on win / hit
    Bullets   m_bullets{ BulletSpeed };         // turret bullets

    State m_state = State::Aiming;
    bool  m_leftStartZone = false; // Needed for the "came back to start" rule
    int   m_attempts = 0;
    bool  m_backRequested = false;
    bool  m_completed = false;                  // level beaten, waiting for the score to be saved
    const char* m_lostMessage = "";             // why the attempt ended
    bool  m_puckDestroyed = false;              // hit by a bullet

    float m_shotTime = 0.0f;                    // seconds since the shot
    float m_levelTime = 0.0f;                   // seconds since the level started (moves the obstacles)
    float m_nextFire = 0.0f;                    // when turrets fire next

    static constexpr float MaxFrameTime = 0.05f;   // Avoid big jumps after a hitch

    // turret timing, counted from the moment of the shot, so the same shot
    // always plays out the same way (these values were used to test level 1)
    static constexpr float FirstShotDelay = 0.8f;    // Seconds before the first bullet
    static constexpr float FireInterval = 1.2f;    // Seconds between bullets
    static constexpr float BulletSpeed = 500.0f;  // Pixels per second
};