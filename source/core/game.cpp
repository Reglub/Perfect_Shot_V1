#include "core/game.h"
#include "core/config.h"
#include "screens/menuScreen.h"
#include "screens/exitPrompt.h"
#include "ui/theme.h"

#include "raylib.h"

#include <memory>

Game::Game()
    : m_window(Config::WindowWidth, Config::WindowHeight, "Perfect Shot")
{
    SetExitKey(KEY_NULL);   // Escape opens the exit prompt instead of closing the game
    m_screens.Push(std::make_unique<MenuScreen>(m_services));
}

// Keep going until a screen asks to quit (which empties the stack)
void Game::Run()
{
    while (!m_screens.IsEmpty())
    {
        Update();
        Draw();
    }
}

void Game::Update()
{
	// Toggles between windowed and fullscreen when F11 is pressed
	if (IsKeyPressed(KEY_F11)) m_window.ToggleFullscreen();

    m_window.FitMouse();   // before any screen reads the mouse

    m_audio.Update();

    // The window's X opens the exit prompt from anywhere, unless an overlay is on top
	// Escape belongs  to each screen, to allow going back to menu when in game.
    if (WindowShouldClose() && !m_screens.TopIsOverlay())
        m_screens.Push(std::make_unique<ExitPrompt>());
    else
        m_screens.Tick();

    // Lock or free the mouse only when the top screen's choice changes
    const bool mouseLock = !m_screens.TopShowCursor();
    if (mouseLock != m_mouseLocked)
    {
        if (mouseLock) DisableCursor();   // hidden inside the game, aim with movement
        else           EnableCursor();
        m_mouseLocked = mouseLock;
    }
}

void Game::Draw()
{
    m_window.BeginFrame(Theme::BackgroundColor());
    m_screens.Draw();
    m_window.EndFrame();
}