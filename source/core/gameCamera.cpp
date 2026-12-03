#include "gameCamera.h"
#include "config.h"

#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>

GameCamera::GameCamera(Rectangle bounds)
    : m_bounds(bounds)
    , m_target{ bounds.x + bounds.width / 2.0f, bounds.y + bounds.height / 2.0f }
{
    // How far out to see the whole level (never past 1: a small level isn't blown up)
    const float fit = std::min(Config::DesignWidth / bounds.width, Config::PlayAreaHeight / bounds.height);
    m_minZoom = std::min(fit, 1.0f);
    KeepInBounds();
}

//------------------------------------------------------------------------------------
// Moving
//------------------------------------------------------------------------------------

void GameCamera::Follow(Vector2 point, float dt)
{
    // Close a fraction of the gap each frame: fast when far away, gentle when close.
    // Using exp() makes it look the same at any frame rate.
    const float amount = 1.0f - std::exp(-FollowSharpness * dt);
    m_target = Vector2Lerp(m_target, point, amount);
    KeepInBounds();
}

void GameCamera::Pan(Vector2 screenDelta)
{
    // Zoomed in, one screen pixel covers less of the level
    m_target = Vector2Add(m_target, Vector2Scale(screenDelta, 1.0f / m_zoom));
    KeepInBounds();
}

void GameCamera::Zoom(float steps, Vector2 screenAnchor)
{
    // Remember what's under the anchor (the mouse), zoom, then slide so it's under the anchor again
    const Vector2 before = ToWorld(screenAnchor);
    m_zoom = Clamp(m_zoom * (1.0f + steps * ZoomStep), m_minZoom, MaxZoom);
    const Vector2 after = ToWorld(screenAnchor);

    m_target = Vector2Add(m_target, Vector2Subtract(before, after));
    KeepInBounds();
}

// The constructor already worked out how far out to zoom to see the whole level (m_minZoom).
// At that zoom the level fits the screen, so KeepInBounds centres it.
void GameCamera::ShowWholeLevel()
{
    m_zoom = m_minZoom;
    KeepInBounds();
}

// Never show past the level's edges. If the level is smaller than the screen
// in one direction, centre it in that direction instead.
void GameCamera::KeepInBounds()
{
    const float halfW = Config::DesignWidth / 2.0f / m_zoom;    // half the screen, in level units
    const float halfH = Config::PlayAreaHeight / 2.0f / m_zoom;

    if (m_bounds.width <= halfW * 2.0f) m_target.x = m_bounds.x + m_bounds.width / 2.0f;
    else m_target.x = Clamp(m_target.x, m_bounds.x + halfW, m_bounds.x + m_bounds.width - halfW);

    if (m_bounds.height <= halfH * 2.0f) m_target.y = m_bounds.y + m_bounds.height / 2.0f;
    else m_target.y = Clamp(m_target.y, m_bounds.y + halfH, m_bounds.y + m_bounds.height - halfH);
}

//------------------------------------------------------------------------------------
// Drawing and converting
//------------------------------------------------------------------------------------

Camera2D GameCamera::ToRaylib() const
{
    // raylib's 2D camera: 'target' (in the level) is drawn at 'offset' (on screen)
    const Vector2 screenCenter = { Config::DesignWidth / 2.0f, Config::PlayAreaHeight / 2.0f };
    return Camera2D{ screenCenter, m_target, 0.0f, m_zoom };
}

// raylib's BeginMode2D can't be used here: Game already uses it to fit the design
// screen into the window, and a second BeginMode2D would replace that instead of
// adding to it. rlgl (the layer under raylib) lets us stack the camera on top.
void GameCamera::Begin() const
{
    rlDrawRenderBatchActive();   // finish anything drawn before, with the old view
    rlPushMatrix();              // remember the current view (the screen fit)
    rlMultMatrixf(MatrixToFloat(GetCameraMatrix2D(ToRaylib())));   // and add the camera on top
}

void GameCamera::End() const
{
    rlDrawRenderBatchActive();   // finish the level, with the camera's view
    rlPopMatrix();               // back to the plain screen, for the HUD
}

Vector2 GameCamera::ToWorld(Vector2 screenPoint) const
{
    return GetScreenToWorld2D(screenPoint, ToRaylib());
}

Vector2 GameCamera::ToScreen(Vector2 worldPoint) const
{
    return GetWorldToScreen2D(worldPoint, ToRaylib());
}