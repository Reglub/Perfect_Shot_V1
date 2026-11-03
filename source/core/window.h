#pragma once

#include <string>

// raylib window. constructor and destructor.
class Window
{
public:
    // constructor
    Window(int width, int height, const std::string& title, int targetFPS = 60);

	// destructor
    ~Window();

    // Only one raylib window can exist, so copying makes no sense
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

private:
    int m_width;
    int m_height;
};