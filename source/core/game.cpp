#include "game.h"
#include "raylib.h"
#include "ui/theme.h"
#include "external/raygui.h"
#include "audio/audio.h"

Game::Game()
    : m_window(1920, 1080, "Perfect Shot")
    , m_screens(m_highScores)
{
}

void Game::Run()
{
    while (!m_exitPrompt.IsExitConfirmed())
    {
        Update();
        Draw();
    }
}

void Game::Update()
{
    m_audio.Update();

    m_exitPrompt.Update();

    if (m_exitPrompt.IsOpen()) return;   // Pause the game while the prompt is up

    if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();

    m_screens.Update();

	if (m_screens.QuitRequested())
	{
		m_exitPrompt.Open();
	}
}

void Game::Draw() const
{
    BeginDrawing();

	// Clear the background with the theme's background color
    ClearBackground(Theme::BackgroundColor());

	// Locks the GUI so the player can't click anything while the exit prompt is open
    if (m_exitPrompt.IsOpen()) GuiLock();   
    m_screens.Draw();
    GuiUnlock();

    // Draw the exit menu, Drawn last so it sits on top of everything
    m_exitPrompt.Draw();

    EndDrawing();
}