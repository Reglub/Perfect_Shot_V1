#pragma once

#include "core/screen.h"
#include "gameplay/match.h"
#include "gameplay/shot.h"
#include "effects/effects.h"
#include "ui/hud.h"
#include "core/input.h"

// Shows one match on screen and feeds it the player's input.
class PlayScreen : public Screen
{
public:
    PlayScreen(int levelNumber, Services& services);

    ScreenRequest Tick() override;
    void Draw() const override;

private:
    Services& m_services;
    Match   m_match;      // every start and restart makes a new PlayScreen, so a new Match
    Shot    m_shot;       // turns the mouse into a shot
    Input   m_input;
    Effects m_effects;    // trail and bursts (listens to events)
    HUD     m_hud;        // on-screen text (listens to events)

    float m_accumulator = 0.0f;                    // frame time not simulated yet
    static constexpr float MaxFrameTime = 0.05f;   // avoid big jumps after a hitch
};