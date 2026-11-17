#include "gameplay.h"
#include "levelList.h"
#include "physics/physics.h"
#include "ui/theme.h"
#include "ui/highScore.h"
#include "core/config.h"

#include "raymath.h"
#include <algorithm>

// m_level must come before m_ball, since the ball needs the level's start position
Gameplay::Gameplay(HighScores& scores)
    : m_scores(scores), m_level(LevelList::Build(1)), m_ball(m_level.GetTeePosition())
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

    if (m_messageTimer > 0.0f) m_messageTimer -= deltaTime;   // count down the message

    // Fixed timestep: the simulation ALWAYS advances in steps of exactly 1/60 s,
    // whatever the state. Leftover time (m_accumulator) carries over to the next frame.
    m_accumulator += deltaTime;
    while (m_accumulator >= FixedStep)
    {
        SimulateStep(FixedStep);
        m_accumulator -= FixedStep;
    }

    // The state only decides whether the player may give input
    if (m_state == State::Aiming && m_shot.Update(m_ball))
        LaunchBall(m_shot.GetDirection(), m_shot.GetPower());

    DeliverEvents();

}

void Gameplay::LaunchBall(Vector2 direction, float power)
{
    m_ball.Launch(Vector2Scale(direction, MaxShotSpeed * power));
    Emit(EventType::ShotFired, m_ball.GetPosition(), power);

    m_state = State::Moving;
    m_strokes++;
    m_shotStart = m_ball.GetPosition();
    m_shotTime = 0.0f;
    m_nextFire = FirstShotDelay;
    m_trail.Clear();
}

//------------------------------------------------------------------------------------
// One fixed step of the simulation
//------------------------------------------------------------------------------------
void Gameplay::SimulateStep(float dt)
{
    AdvancePhysics(dt);
    m_trail.AddPoint(m_ball.GetPosition());
    FireTurrets(dt);
    MoveBullets(dt);
    CheckRules();
}

// Obstacles always move. The ball only moves while a shot is in play.
void Gameplay::AdvancePhysics(float dt)
{
    if (m_state == State::Moving)
    {
        if (Physics::Step(m_ball, m_level, m_levelTime, dt))   // true if the ball hit something
            Emit(EventType::BallHitWall, m_ball.GetPosition());
    }
    else
    {
        m_level.SetTime(m_levelTime + dt);
    }
    m_levelTime += dt;
}

// Turrets fire on a fixed schedule from the moment of the shot
void Gameplay::FireTurrets(float dt)
{
    if (m_state != State::Moving) return;

    m_shotTime += dt;
    if (m_shotTime < m_nextFire) return;

    for (const Turret& turret : m_level.GetTurrets())
        m_bullets.Fire(turret.GetBarrelTip(), turret.GetAngle());
    m_nextFire += FireInterval;
}

// Bullets fly in the same fixed steps in every state
void Gameplay::MoveBullets(float dt)
{
    m_bullets.Update(dt);
    Physics::StopBulletsAtObstacles(m_bullets, m_level.GetObstacles());
}

// The rules are only about a ball in flight
void Gameplay::CheckRules()
{
    if (m_state != State::Moving) return;

    // win condition: ball touches the hole
    if (m_level.IsTouchingHole(m_ball))
    {
        m_ball.Stop();
        m_state = State::Won;
        Emit(EventType::BallInHole, m_ball.GetPosition());

        // save the strokes. Submit returns true if it beat the saved best
        // (it also unlocks the next level in the menu).
        m_newBest = m_scores.Submit(m_levelNumber, m_strokes);
    }

    // hit by a bullet = +1 penalty stroke, back to where this shot was taken
    else if (Physics::BulletHitsBall(m_bullets, m_ball))
    {
        Emit(EventType::BallHitByBullet, m_ball.GetPosition());
        m_strokes++;
        m_bullets.Clear();
        PlaceBall(m_shotStart);
    }

    // friction stopped the ball -> aim again from where it rests
    else if (Vector2Length(m_ball.GetVelocity()) == 0.0f)
    {
        m_state = State::Aiming;
        m_shot.ResetPhase();
    }
}

void Gameplay::Emit(EventType type, Vector2 position, float strength)
{
    m_events.push_back(Event{ type, position, strength });
}

// Events are delivered after the simulation steps, never during them
void Gameplay::DeliverEvents()
{
    for (const Event& event : m_events)
    {
        ReactToEvent(event);
        for (EventListener* listener : m_listeners) listener->OnEvent(event);
    }
    m_events.clear();
}

// TEMP: particles and messages still live in Gameplay. They move to Effects and HUD later.
void Gameplay::ReactToEvent(const Event& event)
{
    switch (event.type)
    {
    case EventType::BallInHole:
        m_particles.Burst(event.position, 40, GOLD);
        break;

    case EventType::BallHitByBullet:
        m_particles.Burst(event.position, 30, RED);
        m_message = "Hit by the turret!  +1 stroke";
        m_messageTimer = MessageTime;
        break;

    default: break;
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