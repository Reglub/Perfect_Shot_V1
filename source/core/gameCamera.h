#pragma once

#include "raylib.h"

// Which part of the level is on screen. It looks at a point in the level, can zoom,
// and never shows anything outside the level's bounds.
//   "screen" = the game's design screen (Config::DesignWidth x DesignHeight), where the HUD lives
//   "world"  = the level, where actors live
// (raylib already uses the name Camera for its 3D camera, hence GameCamera.)
class GameCamera
{
public:
    explicit GameCamera(Rectangle bounds);   // the level's area

    void Follow(Vector2 point, float dt);               // glide toward a point in the level
    void Pan(Vector2 screenDelta);                      // move by an amount on screen
    void Zoom(float steps, Vector2 screenAnchor);       // + in, - out; the point under the anchor stays put
    void ShowWholeLevel();                              // zoom out until the whole level fits, centred

    void Begin() const;   // everything drawn until End() is placed in the level
    void End() const;

    Vector2 ToWorld(Vector2 screenPoint) const;    // e.g. where the mouse is in the level
    Vector2 ToScreen(Vector2 worldPoint) const;    // e.g. where the ball is on screen
    float   GetZoom() const { return m_zoom; }

private:
    Camera2D ToRaylib() const;
    void KeepInBounds();

    Rectangle m_bounds;
    Vector2   m_target;     // the point in the level at the centre of the screen
    float     m_zoom = 1.0f;
    float     m_minZoom;    // zoomed out far enough to see the whole level

    static constexpr float MaxZoom = 2.0f;
    static constexpr float ZoomStep = 0.1f;          // per mouse-wheel notch
    static constexpr float FollowSharpness = 6.0f;   // higher = catches up faster
};
