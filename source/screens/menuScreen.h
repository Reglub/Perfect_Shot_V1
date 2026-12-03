#pragma once

#include "screen.h"

// one sentence: lets the player pick a level and settings.

class MenuScreen : public Screen
{
public:
    explicit MenuScreen(Services& services);

    ScreenRequest Tick() override;   // applies the theme when a setting changed
    void Draw() const override;      // title and credits
    ScreenRequest Gui() override;    // the buttons

private:
    Services& m_services;

    int  m_levelPage = 0;
    int  m_difficulty = 0;         // 0 Normal .. 3 Master
    bool m_darkMode = true;
    bool m_showProgress = false;   // shows the debug reset buttons
    int  m_playerChoice = 0;       // raygui counts toggle buttons from 0: 0 = 1 player .. 3 = 4 players
    int  m_modeChoice = 0;         // 0 = classic, 1 = chaos (only offered with 2+ players)

    // Which theme is loaded
    int  m_appliedDifficulty = -1;
    bool m_appliedDarkMode = true;
};
