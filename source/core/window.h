#pragma once

#include "raylib.h"

// one sentence: open the game window and scale it to the screen size

// The game's window. It opens on construction and closes on destruction, and it fits the
// design screen (Config::DesignWidth x DesignHeight) into whatever size the window really is:
// scaled up or down, centred, with bars on the sides if the shapes don't match.
// Everything inside BeginFrame / EndFrame is drawn in design pixels.
class Window
{
public:
    Window(int width, int height, const char* title, int targetFPS = 60);
    ~Window();

    // Only one raylib window can exist, so copying makes no sense
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void FitMouse() const;                      // once per frame, before input is read: the mouse reports design pixels
    void BeginFrame(Color background) const;    // start drawing a frame, in design pixels
    void EndFrame() const;                      // show it
    void ToggleFullscreen() const;              // switch between windowed and fullscreen

private:
    float   GetScale() const;    // how much the design screen is enlarged to fit
    Vector2 GetOffset() const;   // where its top-left corner sits, so it's centred
};