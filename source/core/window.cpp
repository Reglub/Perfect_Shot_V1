#include "window.h"
#include "config.h"

#include <algorithm>

Window::Window(int width, int height, const char* title, int targetFPS)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);   // smoother shapes (must be before InitWindow)
    InitWindow(width, height, title);
    SetTargetFPS(targetFPS);
}

Window::~Window()
{
    CloseWindow();
}

//------------------------------------------------------------------------------------
// Fitting the design screen into the window
//------------------------------------------------------------------------------------

float Window::GetScale() const
{
    return std::min((float)GetScreenWidth() / Config::DesignWidth,
        (float)GetScreenHeight() / Config::DesignHeight);
}

Vector2 Window::GetOffset() const
{
    const float scale = GetScale();
    return Vector2{ (GetScreenWidth() - Config::DesignWidth * scale) * 0.5f,
                    (GetScreenHeight() - Config::DesignHeight * scale) * 0.5f };
}

// Undo the fit for the mouse, so GetMousePosition() answers in design pixels
void Window::FitMouse() const
{
    const float scale = GetScale();
    const Vector2 offset = GetOffset();
    SetMouseOffset((int)-offset.x, (int)-offset.y);
    SetMouseScale(1.0f / scale, 1.0f / scale);
}

void Window::BeginFrame(Color background) const
{
    // A 2D camera that only scales and shifts: design pixels in, window pixels out
    const Camera2D fit = { GetOffset(), Vector2{ 0, 0 }, 0.0f, GetScale() };

    BeginDrawing();
    ClearBackground(background);
    BeginMode2D(fit);
}

void Window::EndFrame() const
{
    EndMode2D();
    EndDrawing();
}

void Window::ToggleFullscreen() const
{
    ToggleBorderlessWindowed();
}
