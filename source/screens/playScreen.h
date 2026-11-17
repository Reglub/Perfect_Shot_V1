#pragma once

#include "gameplay/match.h"
#include "gameplay/shot.h"
#include "effects/effects.h"
#include "ui/hud.h"
#include "core/input.h"
#include "core/event.h"

#include <optional>
#include <vector>

class HighScores;

// Shows one match on screen and feeds it the player's input.
class PlayScreen
{
public:
    PlayScreen(HighScores& scores, EventListener& sound);

    void Start(int levelNumber);   // begin a brand-new match of this level
    void Update();
    void Draw() const;

    bool BackRequested();          // true once after the player asks to go back to the menu

private:
    HighScores& m_scores;                       // handed to each match, and read for the best score
    std::vector<EventListener*> m_listeners;    // given to each new match: effects, HUD, sound

    std::optional<Match> m_match;               // empty until a level is started
    Shot    m_shot;                             // turns the mouse into a shot
    Input   m_input;
    Effects m_effects;                          // trail and bursts (listens to events)
    HUD     m_hud;                              // on-screen text (listens to events)

    float m_accumulator = 0.0f;                 // frame time not simulated yet
    bool  m_backRequested = false;

    static constexpr float MaxFrameTime = 0.05f;   // avoid big jumps after a hitch
};
