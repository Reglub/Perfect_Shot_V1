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
    m_window.FitMouse();   // before any screen reads the mouse

    m_audio.Update();

    // Escape or the window's X opens the exit prompt from anywhere,
    // unless an overlay (like the prompt itself) is on top: it handles Escape on its own
    const bool quitPressed = WindowShouldClose() || IsKeyPressed(KEY_ESCAPE);
    if (quitPressed && !m_screens.TopIsOverlay())
        m_screens.Push(std::make_unique<ExitPrompt>());
    else
        m_screens.Tick();
}

void Game::Draw()
{
    m_window.BeginFrame(Theme::BackgroundColor());
    m_screens.Draw();
    m_window.EndFrame();
}