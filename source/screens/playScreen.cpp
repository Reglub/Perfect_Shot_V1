#include "screens/playScreen.h"
#include "actors/ball.h"
#include "ui/highScore.h"
#include "raymath.h"

#include <algorithm>

PlayScreen::PlayScreen(int levelNumber, Services& services)
    : m_services(services)
    , m_match(levelNumber, services.scores)
    , m_camera(m_match.GetBounds())
{
    m_match.AddListener(m_effects);
    m_match.AddListener(m_hud);
    m_match.AddListener(services.sound);
}

//------------------------------------------------------------------------------------
// Tick
//------------------------------------------------------------------------------------
ScreenRequest PlayScreen::Tick()
{
    // Restart at stroke 0: a brand-new play screen replaces this one
    if (IsKeyPressed(KEY_R))
        return ScreenRequest::Replace(std::make_unique<PlayScreen>(m_match.GetLevelNumber(), m_services));

    // Back to the menu underneath
    if (IsKeyPressed(KEY_BACKSPACE)) return ScreenRequest::Pop();

    // Limit deltaTime to avoid big jumps after a hitch (e.g. when the window is dragged)
    const float deltaTime = std::min(GetFrameTime(), MaxFrameTime);
    m_effects.Update(deltaTime);
    m_hud.Update(deltaTime);

    // Fixed timestep: the match always advances in steps of exactly Match::FixedStep.
    // Leftover time carries over to the next frame.
    m_accumulator += deltaTime;
    while (m_accumulator >= Match::FixedStep)
    {
        m_match.Step();
        m_effects.FollowBall(m_match.GetBall().GetPosition());
        m_accumulator -= Match::FixedStep;
    }

    // The match decides whether the player may shoot; the cue turns the mouse into a shot
    if (m_match.CanShoot() && m_shot.Update(m_match.GetBall(), m_camera))
    {
        m_match.LaunchBall(m_shot.GetDirection(), m_shot.GetPower());
        m_shot.ResetPhase();   // the next shot starts again at phase 1
    }

    UpdateCamera(deltaTime);

    return ScreenRequest::Stay();
}

// While aiming, the player can look around (WASD / arrows) and zoom (mouse wheel).
// Otherwise, or after Space, the camera follows the ball.
void PlayScreen::UpdateCamera(float dt)
{
    if (m_match.CanShoot())
    {
        const Vector2 keys = {
            (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) - (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)),
            (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) - (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
        };
        if (keys.x != 0.0f || keys.y != 0.0f)
        {
            m_camera.Pan(Vector2Scale(Vector2Normalize(keys), PanSpeed * dt));   // normalised: diagonals aren't faster
            m_lookingAround = true;
        }
        if (IsKeyPressed(KEY_SPACE)) m_lookingAround = false;
    }
    else
    {
        m_lookingAround = false;   // the ball is rolling: watch it
    }

    const float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) m_camera.Zoom(wheel, GetMousePosition());

    if (!m_lookingAround) m_camera.Follow(m_match.GetBall().GetPosition(), dt);
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------
void PlayScreen::Draw() const
{
    const Ball& ball = m_match.GetBall();

    // The level, seen through the camera
    m_camera.Begin();
    m_match.Draw();
    m_effects.DrawTrail();
    if (m_match.CanShoot()) m_shot.Draw(ball);
    ball.Draw();
    m_effects.DrawBursts();
    m_camera.End();

    // On the screen, over the level
    if (m_match.CanShoot()) m_shot.DrawPopup(ball, m_camera);

    const int level = m_match.GetLevelNumber();
    m_hud.DrawStatus(level, m_match.GetStrokes(), m_services.scores.GetBest(level), m_shot);

    if (m_match.IsWon()) m_hud.DrawResult(m_match.GetStrokes(), m_match.IsNewBest());
    else                 m_hud.DrawMessage();
}