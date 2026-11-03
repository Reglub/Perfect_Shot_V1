#include "gameplay/gameplay.h"
#include "gameplay/levelList.h"
#include "physics/physics.h"
#include "ui/theme.h"

#include <algorithm>

Gameplay::Gameplay()
    : m_level(LevelList::Build(1)), m_puck(m_level.GetStartPosition())
{
}

void Gameplay::Start(int levelNumber)
{
    m_levelNumber = levelNumber;
    m_level = LevelList::Build(levelNumber);
    m_attempts = 0;
    m_levelTime = 0.0f;   // Obstacles start moving from the beginning
    m_particles.Clear();
    Restart();
}

void Gameplay::Restart()
{
    m_puck.Stop();
    m_puck.SetPosition(m_level.GetStartPosition());
    m_state = State::Aiming;
    m_leftStartZone = false;
    m_trail.Clear();
    m_bullets.Clear();
    m_puckDestroyed = false;
}

bool Gameplay::BackRequested()
{
    // Return the flag and reset it so it only triggers once (same idea as QuitRequested)
    const bool requested = m_backRequested;
    m_backRequested = false;
    return requested;
}

bool Gameplay::LevelCompleted()
{
    // Return the flag and reset it so it only triggers once
    const bool completed = m_completed;
    m_completed = false;
    return completed;
}

void Gameplay::Update()
{
    if (m_input.IsPressed(Action::Restart))
    {
        if (m_state == State::Won) Start(m_levelNumber);   // Play again: attempts back to 0
        else Restart();                                    // Another attempt: attempts keep counting
        return;
    }

    // TEMP: until there's a Menu button on this screen
    if (IsKeyPressed(KEY_BACKSPACE)) { m_backRequested = true; return; }

    const float deltaTime = std::min(GetFrameTime(), MaxFrameTime);

    m_level.UpdateTurrets(m_puck);   // Turrets aim at the puck
    m_particles.Update(deltaTime);   // bursts keep fading in every state

    // bullets keep flying, and stop at walls
    m_bullets.Update(deltaTime);
    Physics::StopBulletsAtObstacles(m_bullets, m_level.GetObstacles());

    if (m_state != State::Moving)
    {
        m_levelTime += deltaTime;
        m_level.SetTime(m_levelTime);
    }

    switch (m_state)
    {
    case State::Aiming:
        if (m_shot.Update(m_puck))   // Fired this frame
        {
            m_state = State::Moving;
            m_attempts++;
            m_shotTime = 0.0f;
            m_nextFire = FirstShotDelay;
        }
        break;

    case State::Moving:
    {
        // Moves the puck and the obstacles together, starting from this frame's time
        Physics::Step(m_puck, m_level, m_levelTime, deltaTime);
        m_levelTime += deltaTime;
        m_trail.AddPoint(m_puck.GetPosition());

        // turrets fire on a fixed schedule from the moment of the shot
        m_shotTime += deltaTime;
        if (m_shotTime >= m_nextFire)
        {
            for (const Turret& turret : m_level.GetTurrets())
                m_bullets.Fire(turret.GetBarrelTip(), turret.GetAngle());
            m_nextFire += FireInterval;
        }

        const bool inStartZone = m_level.IsInStartZone(m_puck);
        if (!inStartZone) m_leftStartZone = true;

        if (m_level.IsTouchingHole(m_puck)) {
            m_puck.Stop();
            m_state = State::Won;
            m_completed = true;   // ScreenManager picks this up and saves the score
            m_particles.Burst(m_puck.GetPosition(), 40, GOLD);
        }

        else if (m_leftStartZone && inStartZone) { 
            m_puck.Stop(); 
            m_state = State::Lost;
            m_lostMessage = "Back to the start.";
        }
        
        else if (Physics::BulletHitsPuck(m_bullets, m_puck))   // NEW
        {
            m_puck.Stop();
            m_state = State::Lost;
            m_lostMessage = "Hit by the turret!";
            m_puckDestroyed = true;
            m_particles.Burst(m_puck.GetPosition(), 30, RED);
        }
        break;
    }

    case State::Won:
    case State::Lost:
        break;   // Waiting for R
    }
}

void Gameplay::Draw() const
{
    m_level.Draw();
    m_trail.Draw(); // under the puck
    m_bullets.Draw();

    if (m_state == State::Aiming) m_shot.Draw(m_puck);
    if (!m_puckDestroyed) m_puck.Draw();      // hidden once a bullet destroys it
    m_particles.Draw();

    // Text in the theme's colour, so it matches the menu
    const Color text = Theme::TextColor();
    DrawText(TextFormat("Level %i     Attempts: %i", m_levelNumber, m_attempts), 20, 20, 30, text);
    DrawText(TextFormat("Angle: %.1f     Power: %i%%", m_shot.GetAngleDegrees(),
        (int)(m_shot.GetPower() * 100.0f)), 20, 60, 24, text);
    DrawText("Drag back from the puck to aim, scroll for power, release to shoot.   R: restart   Backspace: menu",
        20, GetScreenHeight() - 40, 20, text);

    if (m_state == State::Won)  DrawText("Perfect shot!  Press R to play again", 460, 420, 40, Theme::AccentColor());
    if (m_state == State::Lost) DrawText("Terrible Shot!  Press R to retry", 460, 420, 40, Theme::TextColor());
}