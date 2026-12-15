#include "screens/playScreen.h"
#include "actors/ball.h"
#include "ui/highScore.h"
#include "raymath.h"
#include "core/config.h"
#include "core/input.h"

#include <algorithm>

PlayScreen::PlayScreen(int levelNumber, int playerCount, Match::Mode mode, Services& services)
    : m_services(services)
    , m_match(levelNumber, playerCount, mode, services.scores)
    , m_camera(Rectangle{ m_match.GetBounds().x - 40, m_match.GetBounds().y - 40, m_match.GetBounds().width + 80, m_match.GetBounds().height + 80 })
    , m_shading(m_match.GetHills(), m_match.GetBounds())
    , m_shots(m_match.GetPlayerCount())
{
    m_match.AddListener(m_effects);
    m_match.AddListener(m_hud);
    m_match.AddListener(services.sound);
    if (mode == Match::Mode::Chaos) m_camera.ShowWholeLevel();   // chaos: everyone sees the whole level, always
}

//------------------------------------------------------------------------------------
// Tick
//------------------------------------------------------------------------------------
ScreenRequest PlayScreen::Tick()
{
    // Restart at stroke 0: a brand-new play screen replaces this one, keeps same number of players
    if (IsKeyPressed(KEY_R))
        return ScreenRequest::Replace(std::make_unique<PlayScreen>(
            m_match.GetLevelNumber(), m_match.GetPlayerCount(), m_match.GetMode(), m_services));

    // Back to the menu underneath
    if (IsKeyPressed(KEY_ESCAPE)) return ScreenRequest::Pop();

    // Limit deltaTime to avoid big jumps after a hitch (e.g. when the window is dragged)
    const float deltaTime = std::min(GetFrameTime(), MaxFrameTime);
    m_effects.Update(deltaTime);
    m_hud.Update(deltaTime);

    m_match.Update(deltaTime);
    if (m_match.GetMode() == Match::Mode::Classic)
        m_effects.FollowBall(m_match.GetBall().GetPosition());   // one trail, behind the current ball (chaos: none for now)

    // Each player who may shoot turns their device into a shot. In classic that's one player at a time.
    for (int p = 0; p < m_match.GetPlayerCount(); ++p)
    {
        if (!m_match.CanShoot(p)) continue;

        Shot& shot = m_shots[p];
        if (shot.Update(m_match.GetBall(p), ReadInput(p)))
        {
            m_match.LaunchBall(p, shot.GetDirection(), shot.GetPower(), shot.GetStrikeOffset());
            shot.Reset();   // this player's next shot starts again at phase 1, with no spin
        }
    }

    UpdateCamera(deltaTime);

    return ScreenRequest::Stay();
}

// Classic: only one player shoots at a time, so they can use any device.
// Chaos: player 1 uses the mouse, players 2-4 use controllers 1-3 (raylib numbers them from 0).
PlayerInput PlayScreen::ReadInput(int player) const
{
    if (m_match.GetMode() == Match::Mode::Classic) return Input::ReadAll();
    return Input::Read(player == 0 ? Input::Mouse : player - 1);
}

// While aiming, the player can look around (WASD / arrows) and zoom (mouse wheel).
// Otherwise, or after Space, the camera follows the ball.
void PlayScreen::UpdateCamera(float dt)
{
    if (m_match.GetMode() == Match::Mode::Chaos) return;   // chaos: the camera never moves (no follow, look-around or zoom)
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
    //////////////////////////// CAMERA ////////////////////////////
    // The level, seen through the camera, bottom layer first
    m_camera.Begin();
    m_match.GetLevel().DrawGround();
    m_shading.Draw();     // over the surfaces, under the actors

    // Everything placed on the level except the balls, in the order it was placed
    for (const auto& actor : m_match.GetLevel().GetActors())
        if (dynamic_cast<const Ball*>(actor.get()) == nullptr) actor->Draw();

    m_effects.DrawTrail();

    // Every player who may shoot: their aim line and cue. Then every ball still on the course, on top.
    for (int p = 0; p < m_match.GetPlayerCount(); ++p)
        if (m_match.CanShoot(p)) m_shots[p].Draw(m_match.GetBall(p));
    for (int p = 0; p < m_match.GetPlayerCount(); ++p)
        if (!m_match.IsSunk(p)) m_match.GetBall(p).Draw();

    m_effects.DrawBursts();
    m_camera.End();
    //////////////////////////// CAMERA ////////////////////////////

    // On the screen, over the level: the strike picture beside the ball (classic; chaos shows it in each player's panel)
    for (int p = 0; p < m_match.GetPlayerCount(); ++p)
        if (m_match.GetMode() == Match::Mode::Classic && m_match.CanShoot(p)) m_shots[p].DrawPopup(m_match.GetBall(p), m_camera);

    const int level = m_match.GetLevelNumber();
    if (m_match.GetMode() == Match::Mode::Chaos)
        m_hud.DrawChaosStatus(m_match, m_shots);
    else
        m_hud.DrawStatus(level, m_match.GetStrokes(), m_services.scores.GetBest(level), m_shots[m_match.GetCurrentPlayer()]);

    if (m_match.GetMode() == Match::Mode::Classic && m_match.GetPlayerCount() > 1 && !m_match.IsWon())
        m_hud.DrawTurn(m_match.GetCurrentPlayer(), m_match.GetBall().GetColor());   // in the player's ball colour

    if (!m_match.IsWon())                   m_hud.DrawMessage();
    else if (m_match.GetPlayerCount() == 1) m_hud.DrawResult(m_match.GetStrokes(), m_match.IsNewBest());
    else                                    m_hud.DrawScoreboard(m_match);
}