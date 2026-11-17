#include "screens/playScreen.h"
#include "ui/highScore.h"

#include <algorithm>

PlayScreen::PlayScreen(HighScores& scores, EventListener& sound)
    : m_scores(scores)
{
    m_listeners = { &m_effects, &m_hud, &sound };
}

// A brand-new match each time, so nothing has to be reset by hand
void PlayScreen::Start(int levelNumber)
{
    m_match.emplace(levelNumber, m_scores);
    for (EventListener* listener : m_listeners) m_match->AddListener(*listener);

    m_shot.ResetPhase();
    m_effects.Clear();
    m_hud.Clear();
    m_accumulator = 0.0f;
}

bool PlayScreen::BackRequested()
{
    // Return the flag and reset it so it only triggers once
    const bool requested = m_backRequested;
    m_backRequested = false;
    return requested;
}

//------------------------------------------------------------------------------------
// Update
//------------------------------------------------------------------------------------
void PlayScreen::Update()
{
    if (!m_match) return;

    // restart at stroke 0
    if (m_input.IsPressed(Action::Restart)) { Start(m_match->GetLevelNumber()); return; }

    // back to menu quick button
    if (IsKeyPressed(KEY_BACKSPACE)) { m_backRequested = true; return; }

    // Limit deltaTime to avoid big jumps after a hitch (e.g. when the window is dragged)
    const float deltaTime = std::min(GetFrameTime(), MaxFrameTime);
    m_effects.Update(deltaTime);
    m_hud.Update(deltaTime);

    // Fixed timestep: the match always advances in steps of exactly Match::FixedStep.
    // Leftover time carries over to the next frame.
    m_accumulator += deltaTime;
    while (m_accumulator >= Match::FixedStep)
    {
        m_match->Step();
        m_effects.FollowBall(m_match->GetBall().GetPosition());
        m_accumulator -= Match::FixedStep;
    }

    // The match decides whether the player may shoot; the cue turns the mouse into a shot
    if (m_match->CanShoot() && m_shot.Update(m_match->GetBall()))
    {
        m_match->LaunchBall(m_shot.GetDirection(), m_shot.GetPower());
        m_shot.ResetPhase();   // the next shot starts again at phase 1
    }

    m_match->DeliverEvents();
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------
void PlayScreen::Draw() const
{
    if (!m_match) return;
    const Match& match = *m_match;

    match.GetLevel().Draw();
    m_effects.DrawTrail();
    match.GetBullets().Draw();

    if (match.CanShoot()) m_shot.Draw(match.GetBall());
    match.GetBall().Draw();
    m_effects.DrawBursts();

    const int level = match.GetLevelNumber();
    m_hud.DrawStatus(level, match.GetStrokes(), m_scores.GetBest(level), m_shot);

    if (match.IsWon()) m_hud.DrawResult(match.GetStrokes(), match.IsNewBest());
    else               m_hud.DrawMessage();
}