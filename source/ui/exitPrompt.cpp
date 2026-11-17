#include "exitprompt.h"
#include "raylib.h"
#include "external/raygui.h"
#include "core/config.h"

// the exit prompt is from raylib's example library


ExitPrompt::ExitPrompt()
{
    // Disable the default exit key to allow the exit prompt to handle it instead
    SetExitKey(KEY_NULL);
}

// update has two parts:    1) check if the prompt should open (esc or x button pressed)
//                          2) check if the player clicked Yes or No
void ExitPrompt::Update()
{
    if (!m_exitRequested)
    {
        // Closed: only check whether to open it
        if (WindowShouldClose() || IsKeyPressed(KEY_ESCAPE)) m_exitRequested = true;
    }
    else
    {
        // Open: ENTER or Yes confirms, ESC or No cancels
        if (IsKeyPressed(KEY_ENTER) || m_choice == 1) m_exitConfirmed = true;
        else if (IsKeyPressed(KEY_ESCAPE) || m_choice == 0 || m_choice == 2) m_exitRequested = false;
    }

    // Clear the click so it only counts once
    m_choice = -1;
}

void ExitPrompt::Draw() const
{
    if (!m_exitRequested) return;

    // Darken the screen behind the box
    DrawRectangle(0, 0, Config::DesignWidth, Config::DesignHeight, Fade(BLACK, 0.5f));

    // Center the box on the screen
    Rectangle box = { (Config::DesignWidth - 400) / 2.0f, (Config::DesignHeight - 180) / 2.0f, 400, 180 };

    // guimessagebox -> Returns 1 = Yes, 2 = No, 0 = the box's X button, -1 = nothing clicked
    int result = GuiMessageBox(box, "Quit", "Are you sure you want to exit?", "Yes [Enter];No [Escape]");

    // Save the result so Update() can handle it
    if (result != -1) m_choice = result;
}