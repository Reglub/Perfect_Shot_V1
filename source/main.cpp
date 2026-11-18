#include "core/game.h"
#include "core/config.h"
#include "raylib.h"

// purpose: opens window, runs game, closes window

int main()
{
    // The window opens before the game exists...
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_FULLSCREEN_MODE);   // smoother shapes (must be before InitWindow)
    InitWindow(Config::WindowWidth, Config::WindowHeight, "Perfect Shot");
    SetTargetFPS(60);

    {
        Game game;
        game.Run();
    }   // ...and the game (screens, sounds, everything) is destroyed here, at the closing brace,

    CloseWindow();   // so the window closes last
    return 0;
}