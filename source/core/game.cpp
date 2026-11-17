#include "game.h"
#include "raylib.h"
#include "ui/theme.h"
#include "external/raygui.h"
#include "audio/audio.h"
#include "config.h"
#include "viewport.h"

Game::Game()
// size of the window
    : m_window(Config::WindowWidth, Config::WindowHeight, "Perfect Shot")
    , m_screens(m_highScores, m_audio)
{
}

// update/draw loop: keep going until the player confirms they want to exit
void Game::Run()
{
    while (!m_exitPrompt.IsExitConfirmed())
    {
        Update();
        Draw();
    }
}

// update the current screen (menu or gameplay) and check for exit requests
void Game::Update()
{

    const float scale = Viewport::Scale();
    const Vector2 offset = Viewport::Offset();
    SetMouseOffset((int)-offset.x, (int)-offset.y);
    SetMouseScale(1.0f / scale, 1.0f / scale);

    m_audio.Update();

    // Update the exit prompt first, so it can block the game if it's open
    m_exitPrompt.Update();

    if (m_exitPrompt.IsOpen()) return;   // Pause the game while the exit prompt is up

    // Update the current screen (menu or gameplay)
    m_screens.Update();

    // If the player clicked the menu's Quit button, open the exit prompt
    if (m_screens.QuitRequested())
    {
        m_exitPrompt.Open();
    }
}


// Draw the current screen and the exit prompt (if open)
void Game::Draw() const
{
    Camera2D view = { Viewport::Offset(), Vector2{0,0}, 0.0f, Viewport::Scale() };
    // From raylib: start drawing
    BeginDrawing();

    // Clear the background with the theme's background color
    ClearBackground(Theme::BackgroundColor());

    BeginMode2D(view);

    // Locks the GUI so the player can't click anything while the exit prompt is open
    if (m_exitPrompt.IsOpen()) GuiLock();

    // Draw the current screen (title, level select, or gameplay)
    m_screens.Draw();
    GuiUnlock();

    // Draw the exit menu, Drawn last so it sits on top of everything
    m_exitPrompt.Draw();

    // From raylib: end drawing
    EndMode2D();
    EndDrawing();
}