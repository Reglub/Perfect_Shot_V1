#include "exitprompt.h"
#include "raylib.h"

ExitPrompt::ExitPrompt()
{
    SetExitKey(KEY_NULL);   // Stop ESC from closing instantly; we handle it ourselves
}

void ExitPrompt::Update()
{
    // Detect if X-button or ESC have been pressed to close window
    if (WindowShouldClose() || IsKeyPressed(KEY_ESCAPE)) m_exitRequested = true;

    if (m_exitRequested)
    {
        if (IsKeyPressed(KEY_Y))      m_exitConfirmed = true;
        else if (IsKeyPressed(KEY_N)) m_exitRequested = false;
    }
}

void ExitPrompt::Draw() const
{
    if (!m_exitRequested) return;

    DrawRectangle(0, 300, GetScreenWidth(), 200, BLACK);
    DrawText("Are you sure you want to exit program? [Y/N]", 40, 380, 30, WHITE);
}