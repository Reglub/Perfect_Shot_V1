#include "core/game.h"
#include "core/config.h"
#include "core/viewport.h"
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
    // Keep the mouse lined up with the scaled, centred picture
    const float scale = Viewport::Scale();
    const Vector2 offset = Viewport::Offset();
    SetMouseOffset((int)-offset.x, (int)-offset.y);
    SetMouseScale(1.0f / scale, 1.0f / scale);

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
    Camera2D view = { Viewport::Offset(), Vector2{ 0, 0 }, 0.0f, Viewport::Scale() };

    // From raylib: start drawing
    BeginDrawing();
    ClearBackground(Theme::BackgroundColor());
    BeginMode2D(view);

    m_screens.Draw();

    // From raylib: end drawing
    EndMode2D();
    EndDrawing();
}