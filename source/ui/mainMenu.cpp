#include "mainMenu.h"
#include "theme.h"
#include "highScore.h"
#include "external/raygui.h"
#include <algorithm>
#include "core/config.h"

// unnamed namespace means it is private for this file only - helper functions and constants
namespace
{
    // constants for the main menu: total number of levels and how many fit on a page
    const int kLevelCount = 18;
    const int kLevelsPerPage = 6;

    // Draws text centered horizontally at the given y position
    void DrawCentered(const char* text, int y, int fontSize, Color color)
    {
        // Measure the width of the text and calculate the x position to center it
        int x = (Config::DesignWidth - MeasureText(text, fontSize)) / 2;
        DrawText(text, x, y, fontSize, color);
    }
}

// MainMenu class: handles the main menu screen, including drawing and button clicks
MainMenu::MainMenu(const HighScores& scores) : m_scores(scores) {}

// Update the menu and check if the player clicked a button
MenuAction MainMenu::Update()
{
    // Load a new style when the difficulty tab or dark mode switch changed
    if (m_difficulty != m_appliedDifficulty || m_darkMode != m_appliedDarkMode)
    {
        Theme::ApplyTheme((Difficulty)m_difficulty, m_darkMode);
        m_appliedDifficulty = m_difficulty;
        m_appliedDarkMode = m_darkMode;
    }

    // Counts the click only once by storing the action in a variable, and clearing it after returning
    MenuAction action = m_pending;
    m_pending = MenuAction::None;
    return action;
}

void MainMenu::Draw() const
{
    // Draw the title
    const int titleSize = 100;
    // Measure the width of "PERFECT" and "SHOT" separately to center them together
    const int perfectWidth = MeasureText("PERFECT ", titleSize);
    const int titleWidth = perfectWidth + MeasureText("SHOT", titleSize);
    // Calculate the x position to center the title
    const int titleX = (Config::DesignWidth - titleWidth) / 2;

    // Draw the title with "PERFECT" in the normal text color and "SHOT" in the accent color
    DrawText("PERFECT", titleX, 50, titleSize, Theme::TextColor());
    DrawText("SHOT", titleX + perfectWidth, 50, titleSize, Theme::AccentColor());

    // Draw the credits
    DrawCentered("Made by: Michael Persaud, Eren Ayaz, Michael Bulger", 850, 20, Theme::AccentColor());

    // Draw the version number in the bottom right corner
    GuiLabel({ 1400, 820, 150, 20 }, "Version = 0.1-Alpha");

    //--- Left Box: Changelog -------------------------------------------
    GuiGroupBox({ 60, 200, 460, 620 }, "Changelog");

    // Loop to draw each line of the changelog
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

    // Draw the level buttons and best scores
    for (int level = first; level <= last; level++)
    {
        // A level unlocks once the one before it is beaten
        bool unlocked = (level == 1) || m_scores.HasScore(level - 1);
        if (!unlocked) GuiDisable();

        // Show the best score for the level, or "-" if it hasn't been beaten yet
        const char* best = m_scores.GetBest(level) > 0 ? TextFormat("%d", m_scores.GetBest(level)) : "-";

        int row = level - first;   // 0 to 5 on every page
        Rectangle button = { 590, 290.0f + row * 75, 420, 60 };

        if (GuiButton(button, TextFormat("Level %d        Best: %s", level, best)))
        {
            m_chosenLevel = level;
            m_pending = MenuAction::PlayLevel;
        }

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

    GuiDisable();   // Will enable when endless mode is implemented
    if (GuiButton({ 1100, 230, 420, 60 }, "Endless Mode")) m_pending = MenuAction::Endless;

    // Will enable when the level designer is implemented
    GuiButton({ 1100, 310, 420, 60 }, "Level Designer");
    GuiEnable();

    //--- Lower Right: Settings ---------------------------------------------

    GuiGroupBox({ 1080, 460, 460, 360 }, "Settings");

    GuiToggle({ 1100, 490, 420, 60 }, "Progress", &m_showProgress);

    // Show the debug buttons if the player enabled the "Progress" toggle
    if (m_showProgress)
    {
        if (GuiButton({ 1100, 570, 205, 60 }, "Reset Progress")) m_pending = MenuAction::ResetProgress;
        if (GuiButton({ 1315, 570, 205, 60 }, "Reset Scores"))   m_pending = MenuAction::ResetScores;
    }

    GuiToggle({ 1100, 650, 420, 60 }, m_darkMode ? "Dark Mode" : "Light Mode", &m_darkMode);

    if (GuiButton({ 1100, 730, 420, 60 }, "Quit")) m_pending = MenuAction::Quit;
}