#include "game.h"
#include "raylib.h"

Game::Game()
    : m_window(1600, 900, "Perfect Shot")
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

    m_screens.Update();
}

void Game::Draw() const
{
    BeginDrawing();

    ClearBackground(RAYWHITE);

    m_screens.Draw();
    m_exitPrompt.Draw();   // Drawn last so it sits on top of everything

    EndDrawing();
}