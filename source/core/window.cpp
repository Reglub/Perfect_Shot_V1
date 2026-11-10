#include "window.h"
#include "raylib.h"

// constructor
Window::Window(int width, int height, const std::string& title, int targetFPS)
    : m_width(width), m_height(height)
{
    // From raylib: smoother edges on shapes (must be before InitWindow)
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_FULLSCREEN_MODE);

    // From raylib: create the window and OpenGL context
    InitWindow(m_width, m_height, title.c_str());

    // From raylib: limit the frame rate (default 60)
    SetTargetFPS(targetFPS);
}

// destructor
Window::~Window()
{
    // From raylib: close the window and OpenGL context
    CloseWindow();
}