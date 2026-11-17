#include "screens/exitPrompt.h"
#include "core/config.h"

#include "raylib.h"
#include "external/raygui.h"

ScreenRequest ExitPrompt::Tick()
{
    if (IsKeyPressed(KEY_ENTER))  return ScreenRequest::Quit();
    if (IsKeyPressed(KEY_ESCAPE)) return ScreenRequest::Pop();
    return ScreenRequest::Stay();
}

void ExitPrompt::Draw() const
{
    // Darken the screen behind the box
    DrawRectangle(0, 0, Config::DesignWidth, Config::DesignHeight, Fade(BLACK, 0.5f));
}

ScreenRequest ExitPrompt::Gui()
{
    const Rectangle box = { (Config::DesignWidth - 400) / 2.0f, (Config::DesignHeight - 180) / 2.0f, 400, 180 };

    // GuiMessageBox returns 1 = Yes, 2 = No, 0 = the box's X button, -1 = nothing clicked
    switch (GuiMessageBox(box, "Quit", "Are you sure you want to exit?", "Yes [Enter];No [Escape]"))
    {
    case 1:  return ScreenRequest::Quit();
    case 0:
    case 2:  return ScreenRequest::Pop();
    default: return ScreenRequest::Stay();
    }
}