#include "screenManager.h"
#include "ui/highScore.h"
#include "gameplay/levelList.h"

// update/draw the current screen (menu or gameplay)
void ScreenManager::Update()
{
    switch (m_currentScreen)
    {
    case Screen::Menu:       UpdateMenu();       break;
    case Screen::Gameplay:    UpdateGameplay();    break;
    }
}

void ScreenManager::Draw() const
{
    switch (m_currentScreen)
    {
    case Screen::Menu:       DrawMenu();       break;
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
// Menu
//------------------------------------------------------------------------------------
void ScreenManager::UpdateMenu()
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

void ScreenManager::DrawMenu() const
{
    // Draw Menu screen
	m_mainMenu.Draw();
}

//------------------------------------------------------------------------------------
// Gameplay
//------------------------------------------------------------------------------------
void ScreenManager::UpdateGameplay()
{
    // update the gameplay screen
    m_gameplay.Update();

    // Save the score; HasScore() then becomes true, which unlocks the next level in the menu
    if (m_gameplay.LevelCompleted())
        m_highScores.Submit(m_gameplay.GetLevelNumber(), m_gameplay.GetAttempts());

    // if the player clicked the back button, go back to the menu
    if (m_gameplay.BackRequested()) ChangeTo(Screen::Menu);
}

// Draw the gameplay screen (level, puck, bullets, etc.)
void ScreenManager::DrawGameplay() const
{
    m_gameplay.Draw();
}