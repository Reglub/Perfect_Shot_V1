#include "raylib.h"
#include "window.h"

int main()
{
    // Initialization (window closes itself when 'window' goes out of scope)
    Window window(800, 450, "Perfect Shot");

    // Main game loop
    while (!window.ShouldClose())
    {
        // Update
        //----------------------------------------------------------------------------------
        // TODO: Update your variables here
        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();

        ClearBackground(RAYWHITE);
        DrawText("Congrats! You created your first window!", 190, 200, 20, LIGHTGRAY);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    return 0;
}