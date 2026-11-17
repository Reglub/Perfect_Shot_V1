#include "gameplay.h"
#include "levelList.h"
#include "physics/physics.h"
#include "ui/theme.h"
#include "ui/highScore.h"
#include "audio/audio.h"
#include "core/config.h"

#include "raymath.h"
#include <algorithm>

// m_level must come before m_ball, since the ball needs the level's start position
Gameplay::Gameplay(HighScores& scores, Audio& audio)
    : m_scores(scores), m_audio(audio), m_level(LevelList::Build(1)), m_ball(m_level.GetTeePosition())
{
}

// Start a new level and reset the stroke count
void Gameplay::Start(int levelNumber)
{
    m_levelNumber = levelNumber;
    m_level = LevelList::Build(levelNumber);
    m_strokes = 0;
    m_newBest = false;
    m_message = "";
    m_messageTimer = 0.0f;
    m_levelTime = 0.0f;   // Obstacles start moving from the beginning
    m_particles.Clear();
    m_bullets.Clear();
    PlaceBall(m_level.GetTeePosition());
}

// start a new shot
void Gameplay::PlaceBall(Vector2 position)
{
    m_ball.Stop();
    m_ball.SetPosition(position);
    m_state = State::Aiming;
    m_trail.Clear();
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
    // restart at stroke 0
    if (m_input.IsPressed(Action::Restart))
    {
        Start(m_levelNumber);
        return;
    }

    // back to menu quick button
    if (IsKeyPressed(KEY_BACKSPACE)) { m_backRequested = true; return; }

    // Limit deltaTime to avoid big jumps after a hitch (e.g. when the window is dragged)
    const float deltaTime = std::min(GetFrameTime(), MaxFrameTime);

    m_level.UpdateTurrets(m_ball);   // Turrets aim at the ball
    m_particles.Update(deltaTime);   // bursts keep fading in every state

    // Let the trail catch up to a resting ball, so it shrinks away instead of freezing.
    // Each new point at the ball's position pushes the oldest point off the end.
    if (m_state != State::Moving) m_trail.AddPoint(m_ball.GetPosition());

    if (m_messageTimer > 0.0f) m_messageTimer -= deltaTime;   // count down the message

    // while the ball moves, bullets are part of the fixed-step simulation (SimulateStep).
    // Otherwise they just finish flying (and stop at walls), using the normal frame time.
    if (m_state != State::Moving)
    {
        m_bullets.Update(deltaTime);
        Physics::StopBulletsAtObstacles(m_bullets, m_level.GetObstacles());
    }

    // Obstacles keep moving while aiming. While the ball moves, SimulateStep moves them instead
    if (m_state != State::Moving)
    {
        m_levelTime += deltaTime;
        m_level.SetTime(m_levelTime);
    }

    // game loop machine: Aiming -> Moving -> Won/Lost
    switch (m_state)
    {
    case State::Aiming:
        if (m_shot.Update(m_ball))   // Fired this frame
        {
            m_audio.PlayHit(0.3f + 0.7f * m_shot.GetPower());
            m_state = State::Moving;
            m_strokes++;
            m_shotStart = m_ball.GetPosition();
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
    // won just waiting for the player to restart or go back to the menu
    case State::Won:
        break;
    }
}

//------------------------------------------------------------------------------------
// One fixed step of a moving ball
//------------------------------------------------------------------------------------
void Gameplay::SimulateStep(float dt)
{
    // Moves the ball and the obstacles together, starting from this step's time
    if (Physics::Step(m_ball, m_level, m_levelTime, dt))   // checks to see if the ball has made a collision
    {
        m_audio.PlayHit(0.5f);
    }
    m_levelTime += dt;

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
        m_audio.PlayWin();
        m_particles.Burst(m_ball.GetPosition(), 40, GOLD);

        // save the strokes. Submit returns true if it beat the saved best
        // (it also unlocks the next level in the menu).
        m_newBest = m_scores.Submit(m_levelNumber, m_strokes);
    }

    // hit by a bullet = +1 penalty stroke, back to where this shot was taken
    else if (Physics::BulletHitsBall(m_bullets, m_ball))
    {
        m_particles.Burst(m_ball.GetPosition(), 30, RED);   // Burst where it was hit
        m_strokes++;
        m_bullets.Clear();
        PlaceBall(m_shotStart);
        m_message = "Hit by the turret!  +1 stroke";
        m_messageTimer = MessageTime;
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
    m_ball.Draw();
    m_particles.Draw();

    // Text in the theme's colour, so it matches the menu
    const Color text = Theme::TextColor();
    const Vector2 strike = m_shot.GetStrikePoint();
    // strokes and the saved best ("-" until the level has been finished)
    const int best = m_scores.GetBest(m_levelNumber);
    const char* bestText = (best > 0) ? TextFormat("%i", best) : "-";
    DrawText(TextFormat("Level %i     Strokes: %i     Best: %s", m_levelNumber, m_strokes, bestText), 20, 20, 30, text);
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
    DrawText(TextFormat("%s     R: restart   Backspace: menu", help), 20, Config::DesignHeight - 40, 20, text);

    // messages centred on screen. MeasureText gives a text's width in pixels,
    // so (screen width - text width) / 2 is where it must start to be centred.
    auto drawCentered = [](const char* message, int y, int size, Color color)
        {
            DrawText(message, (Config::DesignWidth - MeasureText(message, size)) / 2, y, size, color);
        };

    if (m_state == State::Won)
    {
        const char* result = (m_strokes == 1) ? "Hole in one!"
            : TextFormat("In the hole in %i strokes!", m_strokes);
        drawCentered(result, 410, 40, Theme::AccentColor());
        drawCentered(m_newBest ? "New best!  Press R to play again" : "Press R to play again",
            450, 24, Theme::AccentColor());
    }
    else if (m_messageTimer > 0.0f)
    {
        drawCentered(m_message, 443, 32, Theme::AccentColor());
    }
}