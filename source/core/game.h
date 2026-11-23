#pragma once

#include "window.h"

#include "screens/screen.h"
#include "screens/screenStack.h"
#include "ui/highScore.h"
#include "audio/audio.h"

// one sentence: Runs the main loop until the player quits.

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

	bool m_mouseLocked = false;   // locks the mouse during gameplay
};