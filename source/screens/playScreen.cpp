#include "screens/playScreen.h"
#include "ui/highScore.h"

#include <algorithm>

PlayScreen::PlayScreen(int levelNumber, Services& services)
    : m_services(services)
    , m_match(levelNumber, services.scores)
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
    if (m_input.IsPressed(Action::Restart))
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
    if (m_match.CanShoot() && m_shot.Update(m_match.GetBall()))
    {
        m_match.LaunchBall(m_shot.GetDirection(), m_shot.GetPower());
        m_shot.ResetPhase();   // the next shot starts again at phase 1
    }

    m_match.DeliverEvents();
    return ScreenRequest::Stay();
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------
void PlayScreen::Draw() const
{
    m_match.GetLevel().Draw();
    m_effects.DrawTrail();
    m_match.GetBullets().Draw();

    if (m_match.CanShoot()) m_shot.Draw(m_match.GetBall());
    m_match.GetBall().Draw();
    m_effects.DrawBursts();

    const int level = m_match.GetLevelNumber();
    m_hud.DrawStatus(level, m_match.GetStrokes(), m_services.scores.GetBest(level), m_shot);

    if (m_match.IsWon()) m_hud.DrawResult(m_match.GetStrokes(), m_match.IsNewBest());
    else                 m_hud.DrawMessage();
}