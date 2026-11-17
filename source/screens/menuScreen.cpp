#include "screens/menuScreen.h"
#include "screens/playScreen.h"
#include "screens/exitPrompt.h"
#include "gameplay/levelList.h"
#include "ui/theme.h"
#include "ui/highScore.h"
#include "core/config.h"
#include "external/raygui.h"

#include <algorithm>

// unnamed namespace means it is private for this file only - helper functions and constants
namespace
{
    // total number of levels and how many fit on a page
    const int kLevelCount = 18;
    const int kLevelsPerPage = 6;

    // Draws text centered horizontally at the given y position
    void DrawCentered(const char* text, int y, int fontSize, Color color)
    {
        int x = (Config::DesignWidth - MeasureText(text, fontSize)) / 2;
        DrawText(text, x, y, fontSize, color);
    }
}

MenuScreen::MenuScreen(Services& services) : m_services(services) {}

ScreenRequest MenuScreen::Tick()
{
    // Load a new style when the difficulty tab or dark mode switch changed
    if (m_difficulty != m_appliedDifficulty || m_darkMode != m_appliedDarkMode)
    {
        Theme::ApplyTheme((Difficulty)m_difficulty, m_darkMode);
        m_appliedDifficulty = m_difficulty;
        m_appliedDarkMode = m_darkMode;
    }
    return ScreenRequest::Stay();
}

void MenuScreen::Draw() const
{
    // Title: "PERFECT" in the text colour and "SHOT" in the accent colour, centred together
    const int titleSize = 100;
    const int perfectWidth = MeasureText("PERFECT ", titleSize);
    const int titleWidth = perfectWidth + MeasureText("SHOT", titleSize);
    const int titleX = (Config::DesignWidth - titleWidth) / 2;

    DrawText("PERFECT", titleX, 50, titleSize, Theme::TextColor());
    DrawText("SHOT", titleX + perfectWidth, 50, titleSize, Theme::AccentColor());

    DrawCentered("Made by: Michael Persaud, Eren Ayaz, Michael Bulger", 850, 20, Theme::AccentColor());
}

ScreenRequest MenuScreen::Gui()
{
    ScreenRequest request;   // what was clicked; acted on after the whole menu is drawn

    // Version number in the bottom right corner
    GuiLabel({ 1400, 820, 150, 20 }, "Version = 0.1-Alpha");

    //--- Left Box: Changelog -------------------------------------------
    GuiGroupBox({ 60, 200, 460, 620 }, "Changelog");

    const char* changelog[] =
    { "v0.1 - Alpha",
        "-Created main menu",
        "-Added menu music"
    };
    for (int i = 0; i < 3; i++)
        GuiLabel({ 80, 220.0f + i * 30, 420, 30 }, changelog[i]);

    //--- Middle: difficulty + levels ------------------------------------
    GuiGroupBox({ 570, 200, 460, 620 }, "Levels");

    GuiToggleGroup({ 590, 220, 103, 40 }, "Normal;Hard;Expert;Master", &m_difficulty);

    // Which levels are on the page
    const int pageCount = (kLevelCount + kLevelsPerPage - 1) / kLevelsPerPage;
    const int first = m_levelPage * kLevelsPerPage + 1;
    const int last = std::min(first + kLevelsPerPage - 1, kLevelCount);

    // Level buttons with best scores
    for (int level = first; level <= last; level++)
    {
        // A level unlocks once the one before it is beaten
        const bool unlocked = (level == 1) || m_services.scores.HasScore(level - 1);
        if (!unlocked) GuiDisable();

        // The best score for the level, or "-" if it hasn't been beaten yet
        const int bestScore = m_services.scores.GetBest(level);
        const char* best = bestScore > 0 ? TextFormat("%d", bestScore) : "-";

        const int row = level - first;   // 0 to 5 on every page
        const Rectangle button = { 590, 290.0f + row * 75, 420, 60 };

        // Start the level, if it has been made yet
        if (GuiButton(button, TextFormat("Level %d        Best: %s", level, best)) && LevelList::Exists(level))
            request = ScreenRequest::Push(std::make_unique<PlayScreen>(level, m_services));

        GuiEnable();
    }

    // Page arrows under the buttons
    if (m_levelPage == 0) GuiDisable();
    if (GuiButton({ 590, 750, 60, 50 }, "<")) m_levelPage--;
    GuiEnable();

    GuiLabel({ 750, 750, 200, 50 }, TextFormat("Page %d / %d", m_levelPage + 1, pageCount));

    if (m_levelPage == pageCount - 1) GuiDisable();
    if (GuiButton({ 950, 750, 60, 50 }, ">")) m_levelPage++;
    GuiEnable();

    //--- Upper Right: Other Modes ---------------------------------------------
    GuiGroupBox({ 1080, 200, 460, 200 }, "Other Modes");

    GuiDisable();   // Will enable when these are implemented
    GuiButton({ 1100, 230, 420, 60 }, "Endless Mode");
    GuiButton({ 1100, 310, 420, 60 }, "Level Designer");
    GuiEnable();

    //--- Lower Right: Settings ---------------------------------------------
    GuiGroupBox({ 1080, 460, 460, 360 }, "Settings");

    GuiToggle({ 1100, 490, 420, 60 }, "Progress", &m_showProgress);

    // Debug buttons, shown when the "Progress" toggle is on
    if (m_showProgress)
    {
        if (GuiButton({ 1100, 570, 205, 60 }, "Reset Progress")) m_services.scores.Clear();
        if (GuiButton({ 1315, 570, 205, 60 }, "Reset Scores"))   m_services.scores.ResetBestScores();
    }

    GuiToggle({ 1100, 650, 420, 60 }, m_darkMode ? "Dark Mode" : "Light Mode", &m_darkMode);

    if (GuiButton({ 1100, 730, 420, 60 }, "Quit"))
        request = ScreenRequest::Push(std::make_unique<ExitPrompt>());

    return request;
}