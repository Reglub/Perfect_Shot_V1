#pragma once

#include "ui/mainMenu.h"
#include "gameplay/gameplay.h"
#include "core/event.h"

// All the screens in the game. Add new ones here.
enum class Screen
{
    Menu,
    Gameplay
};

class HighScores;

// Tracks which screen is active and runs its update/draw code.
class ScreenManager
{
public:
    // Non-const so the progress buttons can reset scores
    explicit ScreenManager(HighScores& scores, EventListener& sound)
        : m_highScores(scores), m_mainMenu(scores), m_gameplay(scores)
    {
        m_gameplay.AddListener(sound);
    }

    // public pair of update/draw methods that are used by game to call the private ones for the current screen
    void Update();
    void Draw() const;

    // True once after the menu's Quit button was clicked
    bool QuitRequested();

    void   ChangeTo(Screen screen) { m_currentScreen = screen; }

private:
    // One update/draw pair per screen
    void UpdateMenu();
    void UpdateGameplay();

    void DrawMenu() const;
    void DrawGameplay() const;

    Screen m_currentScreen = Screen::Menu;
    HighScores& m_highScores;
    MainMenu m_mainMenu;
    Gameplay m_gameplay;
    bool m_quitRequested = false;
};
