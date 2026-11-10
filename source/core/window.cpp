#include "window.h"
#include "raylib.h"

Window::Window(int width, int height, const std::string& title, int targetFPS)
    : m_width(width), m_height(height)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_BORDERLESS_WINDOWED_MODE);   // Smoother edges on shapes (must be before InitWindow)
    InitWindow(m_width, m_height, title.c_str());
    SetTargetFPS(targetFPS);
}

Window::~Window()
{
    CloseWindow();   // Close window and OpenGL context
}

bool Window::ShouldClose() const
{
    return WindowShouldClose();   // Detect window close button or ESC key
}