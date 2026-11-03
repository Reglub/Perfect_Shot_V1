#include "screenManager.h"
#include "ui/highScore.h"
#include "gameplay/levelList.h"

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

bool ScreenManager::QuitRequested()
{
	// Return the quit flag and reset it so it only triggers once
    bool requested = m_quitRequested;
    m_quitRequested = false;
    return requested;
}

//------------------------------------------------------------------------------------
// Title
//------------------------------------------------------------------------------------
void ScreenManager::UpdateTitle()
{
	// Update the main menu and check if the player clicked something
    switch (m_mainMenu.Update())
    {
        // A level button was clicked: start it (if that level has been made yet)
    case MenuAction::PlayLevel:
        if (LevelList::Exists(m_mainMenu.GetChosenLevel()))
        {
            m_gameplay.Start(m_mainMenu.GetChosenLevel());
            ChangeTo(Screen::Gameplay);
        }
        break;

		// If the player clicked "Quit", set the quit flag so the game can show exit prompt
    case MenuAction::Quit: m_quitRequested = true; break;

		// Progress buttons
    case MenuAction::ResetProgress: m_highScores.Clear();           break;
    case MenuAction::ResetScores:   m_highScores.ResetBestScores(); break;

	default: break;   // Will implement other actions later
    }
}

void ScreenManager::DrawTitle() const
{
    // TODO: Draw title screen
	m_mainMenu.Draw();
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
    m_gameplay.Update();

    // Save the score; HasScore() then becomes true, which unlocks the next level in the menu
    if (m_gameplay.LevelCompleted())
        m_highScores.Submit(m_gameplay.GetLevelNumber(), m_gameplay.GetAttempts());

    if (m_gameplay.BackRequested()) ChangeTo(Screen::Title);
}

void ScreenManager::DrawGameplay() const
{
    m_gameplay.Draw();
}