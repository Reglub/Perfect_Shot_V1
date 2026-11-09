#include "gameplay.h"
#include "levelList.h"
#include "physics/physics.h"
#include "ui/theme.h"

#include "raymath.h"
#include <algorithm>

// m_level must come before m_ball, since the ball needs the level's start position
Gameplay::Gameplay()
    : m_level(LevelList::Build(1)), m_ball(m_level.GetTeePosition())
{
}

// Start a new level and reset the attempt count
void Gameplay::Start(int levelNumber)
{
    m_levelNumber = levelNumber;
    m_level = LevelList::Build(levelNumber);
    m_attempts = 0;
    m_particles.Clear();
    Restart();
}

// Put the ball back for another attempt, but keep the attempt count
void Gameplay::Restart()
{
    m_ball.Stop();
    m_ball.SetPosition(m_level.GetTeePosition());
    m_state = State::Aiming;
    m_trail.Clear();
    m_bullets.Clear();
    m_ballDestroyed = false;
    m_shot.ResetPhase();
}

bool Gameplay::BackRequested()
{
    // Return the flag and reset it so it only triggers once (same idea as QuitRequested)
    const bool requested = m_backRequested;
    m_backRequested = false;
    return requested;
}

//------------------------------------------------------------------------------------
// Update
//------------------------------------------------------------------------------------
void Gameplay::Update()
{
    if (m_input.IsPressed(Action::Restart))
    {
        if (m_state == State::Won) Start(m_levelNumber);   // Play again: attempts back to 0
        else Restart();                                    // Another attempt: attempts keep counting
        return;
    }

    // back to menu quick button
    if (IsKeyPressed(KEY_BACKSPACE)) { m_backRequested = true; return; }

	// Limit deltaTime to avoid big jumps after a hitch (e.g. when the window is dragged)
    const float deltaTime = std::min(GetFrameTime(), MaxFrameTime);

    m_level.UpdateTurrets(m_ball);   // Turrets aim at the ball
    m_particles.Update(deltaTime);   // bursts keep fading in every state

    // while the ball moves, bullets are part of the fixed-step simulation (SimulateStep).
    // Otherwise they just finish flying (and stop at walls), using the normal frame time.
    if (m_state != State::Moving)
    {
        m_bullets.Update(deltaTime);
        Physics::StopBulletsAtObstacles(m_bullets, m_level.GetObstacles());
    }
	
    // game loop machine: Aiming -> Moving -> Won/Lost
    switch (m_state)
    {
    case State::Aiming:
        if (m_shot.Update(m_ball))   // Fired this frame
        {
            m_state = State::Moving;
            m_attempts++;
            m_shotTime = 0.0f;
            m_nextFire = FirstShotDelay;
            m_accumulator = 0.0f;
            m_trail.Clear();
        }
        break;

    case State::Moving:
    {
        // timestep, leftovers (m_accumulator) from last frame are added to next frame
        m_accumulator += deltaTime;
        while (m_accumulator >= FixedStep && m_state == State::Moving)
        {
            SimulateStep(FixedStep);
            m_accumulator -= FixedStep;
        }
        break;
        
    }
	// won and loss states are currently just waiting for the player to restart or go back to the menu
    case State::Won:
    case State::Lost:
        break;
    }
}

//------------------------------------------------------------------------------------
// One fixed step of a moving ball
//------------------------------------------------------------------------------------
void Gameplay::SimulateStep(float dt)
{
    Physics::Step(m_ball, m_level, dt);   // physics now uses the level (friction, bounds)
    m_trail.AddPoint(m_ball.GetPosition());

    // turrets fire on a fixed schedule from the moment of the shot
    m_shotTime += dt;
    if (m_shotTime >= m_nextFire)
    {
        for (const Turret& turret : m_level.GetTurrets())
            m_bullets.Fire(turret.GetBarrelTip(), turret.GetAngle());
        m_nextFire += FireInterval;
    }

    // bullets fly in the same fixed steps as the ball, so hits are the same every time
    m_bullets.Update(dt);
    Physics::StopBulletsAtObstacles(m_bullets, m_level.GetObstacles());

    // win condition: ball touches the hole
    if (m_level.IsTouchingHole(m_ball))
    {
        m_ball.Stop();
        m_state = State::Won;
        m_particles.Burst(m_ball.GetPosition(), 40, GOLD);
    }

    // hit by a bullet = lose
    else if (Physics::BulletHitsBall(m_bullets, m_ball))
    {
        m_ball.Stop();
        m_state = State::Lost;
        m_lostMessage = "Hit by the turret!";
        m_ballDestroyed = true;
        m_particles.Burst(m_ball.GetPosition(), 30, RED);
    }

    // friction stopped the ball -> aim again from where it rests
    else if (Vector2Length(m_ball.GetVelocity()) == 0.0f)
    {
        m_state = State::Aiming;
        m_shot.ResetPhase();
    }
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------
void Gameplay::Draw() const
{
    m_level.Draw();
    m_trail.Draw();
    m_bullets.Draw();

    if (m_state == State::Aiming) m_shot.Draw(m_ball);
    if (!m_ballDestroyed) m_ball.Draw();      // ball hidden once a bullet destroys it
    m_particles.Draw();

    // Text in the theme's colour, so it matches the menu
    const Color text = Theme::TextColor();
    const Vector2 strike = m_shot.GetStrikePoint();
    DrawText(TextFormat("Level %i     Attempts: %i", m_levelNumber, m_attempts), 20, 20, 30, text);
    DrawText(TextFormat("Angle: %.1f     Strike: %+.2f, %+.2f     Power: %i%%",
        m_shot.GetAngleDegrees(), strike.x, strike.y, (int)(m_shot.GetPower() * 100.0f)),
        20, 60, 24, text);

    // Instructions at the bottom of the screen, in a smaller font
    const char* help = "";
    switch (m_shot.GetPhase())
    {
    case Shot::Phase::Angle: help = "1. Aim: move the mouse, click to lock"; break;
    case Shot::Phase::Spin:  help = "2. Strike point: move over the ball picture, click to lock  (right-click: back)"; break;
    case Shot::Phase::Power: help = "3. Power: drag the cue back and release (right-click: back)"; break;
    }
    DrawText(TextFormat("%s     R: restart   Backspace: menu", help), 20, GetScreenHeight() - 40, 20, text);

    if (m_state == State::Won)  DrawText("Perfect shot!  Press R to play again", 560, 420, 40, Theme::AccentColor());
    if (m_state == State::Lost) DrawText("Back to the start.  Press R to retry", 560, 420, 40, Theme::AccentColor());
}