#include "screenManager.h"

void ScreenManager::Update()
{
    switch (m_currentScreen)
    {
    case Screen::Title:       UpdateTitle();       break;
    case Screen::LevelSelect: UpdateLevelSelect(); break;
    case Screen::Gameplay:    UpdateGameplay();    break;
    }
}

void ScreenManager::Draw() const
{
    switch (m_currentScreen)
    {
    case Screen::Title:       DrawTitle();       break;
    case Screen::LevelSelect: DrawLevelSelect(); break;
    case Screen::Gameplay:    DrawGameplay();    break;
    }
}

//------------------------------------------------------------------------------------
// Title
//------------------------------------------------------------------------------------
void ScreenManager::UpdateTitle()
{
    // TODO: e.g. ChangeTo(Screen::LevelSelect) when the player presses start
}

void ScreenManager::DrawTitle() const
{
    // TODO: Draw title screen
}

//------------------------------------------------------------------------------------
// Level Select
//------------------------------------------------------------------------------------
void ScreenManager::UpdateLevelSelect()
{
    // TODO: Pick a level, then ChangeTo(Screen::Gameplay)
}

void ScreenManager::DrawLevelSelect() const
{
    // TODO: Draw level list (and best score per level)
}

//------------------------------------------------------------------------------------
// Gameplay
//------------------------------------------------------------------------------------
void ScreenManager::UpdateGameplay()
{
    // TODO: Update ball, physics, etc.
}

void ScreenManager::DrawGameplay() const
{
    // TODO: Draw level and ball
}