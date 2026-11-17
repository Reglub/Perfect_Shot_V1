#pragma once

#include "core/window.h"
#include "core/screen.h"
#include "core/screenStack.h"
#include "ui/highScore.h"
#include "audio/audio.h"

// Runs the main loop until the player quits.
class Game
{
public:
    Game();
    void Run();

private:
    void Update();
    void Draw();

    // Order matters: members are created top to bottom, so the window must come first
    Window      m_window;
    Audio       m_audio;
    HighScores  m_highScores;
    Services    m_services{ m_highScores, m_audio };   // what screens may use
    ScreenStack m_screens;
};