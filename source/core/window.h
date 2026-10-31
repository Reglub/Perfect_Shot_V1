#pragma once

#include <string>

// Owns the raylib window + OpenGL context.
// The window opens when a Window is created and closes automatically
// when it goes out of scope (RAII), so you never forget CloseWindow().
class Window
{
public:
    Window(int width, int height, const std::string& title, int targetFPS = 60);
    ~Window();

    // Only one raylib window can exist, so copying makes no sense
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool ShouldClose() const;   // True when the close button or ESC is pressed

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }

private:
    int m_width;
    int m_height;
};