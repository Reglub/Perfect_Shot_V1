#pragma once

#include "screen.h"

#include "core/gameCamera.h"
#include "gameplay/match.h"
#include "gameplay/shot.h"
#include "effects/effects.h"
#include "ui/hud.h"
#include "effects/groundShading.h"

// one sentence: shows the match to the player

class PlayScreen : public Screen
{
public:
    PlayScreen(int levelNumber, int playerCount, Services& services);

    ScreenRequest Tick() override;
    void Draw() const override;

private:
    Services& m_services;
    Match      m_match;     // every start and restart makes a new PlayScreen, so a new Match
    GameCamera m_camera;    // which part of the level is on screen (after m_match: it needs the level's size)
    GroundShading m_shading;   // the hills' light and shade (after m_match: it's built from the level's hills)
    Shot    m_shot;       // turns the mouse into a shot
    Effects m_effects;    // trail and bursts (listens to events)
    HUD     m_hud;        // on-screen text (listens to events)

    void UpdateCamera(float dt);
    bool m_lookingAround = false;   // the player moved the camera away from the ball
	bool ShowCursor() const override { return false; } // hides the mouse cursor while playing

    static constexpr float MaxFrameTime = 0.05f;   // avoid big jumps after a hitch
    static constexpr float PanSpeed = 900.0f;      // looking around, screen pixels per second
};