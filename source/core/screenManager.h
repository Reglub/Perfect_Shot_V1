#pragma once

// All the screens in the game. Add new ones here.
enum class Screen
{
    Title,
    LevelSelect,
    Gameplay
};

// Tracks which screen is active and runs its update/draw code.
class ScreenManager
{
public:
    void Update();
    void Draw() const;

    void   ChangeTo(Screen screen) { m_currentScreen = screen; }
    Screen GetCurrent() const { return m_currentScreen; }

private:
    // One update/draw pair per screen
    void UpdateTitle();
    void UpdateLevelSelect();
    void UpdateGameplay();

    void DrawTitle() const;
    void DrawLevelSelect() const;
    void DrawGameplay() const;

    Screen m_currentScreen = Screen::Title;
};
