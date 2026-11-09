#include "gameplay.h"
#include "levelList.h"
#include "physics/physics.h"
#include "ui/theme.h"

#include <algorithm>

// m_level must come before m_ball, since the ball needs the level's start position
Gameplay::Gameplay()
    : m_level(LevelList::Build(1)), m_ball(m_level.GetStartPosition())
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
    m_ball.SetPosition(m_level.GetStartPosition());
    m_state = State::Aiming;
    m_leftStartZone = false;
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

    // bullets keep flying, and stop at walls
    m_bullets.Update(deltaTime);
    Physics::StopBulletsAtObstacles(m_bullets, m_level.GetObstacles());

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
        }
        break;

    case State::Moving:
    {
        Physics::Step(m_ball, m_level.GetObstacles(), deltaTime);
        m_trail.AddPoint(m_ball.GetPosition());

        // turrets fire on a fixed schedule from the moment of the shot
        m_shotTime += deltaTime;
        if (m_shotTime >= m_nextFire)
        {
            for (const Turret& turret : m_level.GetTurrets())
                m_bullets.Fire(turret.GetBarrelTip(), turret.GetAngle());
            m_nextFire += FireInterval;
        }

		// keeping track of leaving the start zone
        const bool inStartZone = m_level.IsInStartZone(m_ball);
        if (!inStartZone) m_leftStartZone = true;
        
		// win condition: ball touches the hole
        if (m_level.IsTouchingHole(m_ball)) { 
            m_ball.Stop(); 
            m_state = State::Won;
            m_particles.Burst(m_ball.GetPosition(), 40, GOLD);
        }

        // coming back to start zone = lose
        else if (m_leftStartZone && inStartZone) { 
            m_ball.Stop(); 
            m_state = State::Lost;
            m_lostMessage = "Back to the start.";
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
        break;
    }
	// won and loss states are currently just waiting for the player to restart or go back to the menu
    case State::Won:
    case State::Lost:
        break;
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