#include "screens/playScreen.h"
#include "actors/ball.h"
#include "ui/highScore.h"
#include "raymath.h"
#include "core/config.h"
#include "core/input.h"

#include <algorithm>

PlayScreen::PlayScreen(int levelNumber, int playerCount, Services& services)
    : m_services(services)
    , m_match(levelNumber, playerCount, services.scores)
    , m_camera(m_match.GetBounds())
    , m_shading(m_match.GetHills(), m_match.GetBounds())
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
    // Restart at stroke 0: a brand-new play screen replaces this one, keeps same number of players
    if (IsKeyPressed(KEY_R))
        return ScreenRequest::Replace(std::make_unique<PlayScreen>(m_match.GetLevelNumber(), m_match.GetPlayerCount(), m_services));

    // Back to the menu underneath
    if (IsKeyPressed(KEY_ESCAPE)) return ScreenRequest::Pop();

    // Limit deltaTime to avoid big jumps after a hitch (e.g. when the window is dragged)
    const float deltaTime = std::min(GetFrameTime(), MaxFrameTime);
    m_effects.Update(deltaTime);
    m_hud.Update(deltaTime);

    m_match.Update(deltaTime);
    m_effects.FollowBall(m_match.GetBall().GetPosition());

    // The match decides whether the player may shoot; the cue turns the mouse into a shot
    if (m_match.CanShoot() && m_shot.Update(m_match.GetBall(), Input::ReadAll()))
    {
        m_match.LaunchBall(m_shot.GetDirection(), m_shot.GetPower(), m_shot.GetStrikeOffset());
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
    if (wheel != 0.0f) m_camera.Zoom(wheel, Vector2{ Config::DesignWidth / 2.0f, Config::PlayAreaHeight / 2.0f });

    static bool  zoomedOut = false;
    static bool  zooming = false;     
    static float savedZoom = 1.0f;     
    const Vector2 centre = { Config::DesignWidth / 2.0f, Config::PlayAreaHeight / 2.0f };

    if (IsKeyPressed(KEY_F))
    {
        zoomedOut = !zoomedOut;
        if (zoomedOut) savedZoom = m_camera.GetZoom();   
        m_lookingAround = false;            
        zooming = true;
    }

    if (zooming)
    {
        const float goalZoom = zoomedOut ? 0.01f : savedZoom;   
        const float before = m_camera.GetZoom();
        const float next = before + (goalZoom - before) * (1.0f - expf(-5.0f * dt));
        m_camera.Zoom((next / before - 1.0f) * 10.0f, centre);

        
        if (fabsf(m_camera.GetZoom() - before) < 0.0005f) zooming = false;
    }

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
    m_match.DrawGround();
    m_shading.Draw();     // over the surfaces, under the actors
    m_match.DrawActors();
    m_effects.DrawTrail();
    if (m_match.CanShoot()) m_shot.Draw(ball);
    ball.Draw();
    m_effects.DrawBursts();
    m_camera.End();

    // On the screen, over the level
    if (m_match.CanShoot()) m_shot.DrawPopup(ball, m_camera);

    const int level = m_match.GetLevelNumber();
    m_hud.DrawStatus(level, m_match.GetStrokes(), m_services.scores.GetBest(level), m_shot);

    if (m_match.GetPlayerCount() > 1 && !m_match.IsWon())
        m_hud.DrawTurn(m_match.GetCurrentPlayer(), m_match.GetBall().GetColor());   // in the player's ball colour

    if (!m_match.IsWon())                   m_hud.DrawMessage();
    else if (m_match.GetPlayerCount() == 1) m_hud.DrawResult(m_match.GetStrokes(), m_match.IsNewBest());
    else                                    m_hud.DrawScoreboard(m_match);
}