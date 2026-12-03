#pragma once

// same folder
#include "screen.h"

// same project
#include "core/gameCamera.h"
#include "gameplay/match.h"
#include "gameplay/shot.h"
#include "effects/effects.h"
#include "ui/hud.h"
#include "effects/groundShading.h"
#include "core/input.h"

// standard library
#include <vector>

// one sentence: shows the match to the player

class PlayScreen : public Screen
{
public:
    PlayScreen(int levelNumber, int playerCount, Match::Mode mode, Services& services);

    ScreenRequest Tick() override;
    void Draw() const override;

private:
    Services& m_services;
    Match      m_match;     // every start and restart makes a new PlayScreen, so a new Match
    GameCamera m_camera;    // which part of the level is on screen (after m_match: it needs the level's size)
    GroundShading m_shading;   // the hills' light and shade (after m_match: it's built from the level's hills)
    std::vector<Shot> m_shots;   // one cue per player (after m_match: it needs the player count)
    Effects m_effects;    // trail and bursts (listens to events)
    HUD     m_hud;        // on-screen text (listens to events)

    void UpdateCamera(float dt);
    PlayerInput ReadInput(int player) const;   // which device this player uses
    bool m_lookingAround = false;   // the player moved the camera away from the ball
	bool ShowCursor() const override { return false; } // hides the mouse cursor while playing

    static constexpr float MaxFrameTime = 0.05f;   // avoid big jumps after a hitch
    static constexpr float PanSpeed = 900.0f;      // looking around, screen pixels per second
};