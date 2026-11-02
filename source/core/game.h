#pragma once

#include "window.h"
#include "ui/exitprompt.h"
#include "ui/highscore.h"
#include "screenManager.h"
#include "audio/audio.h"

// Owns everything in the game and runs the main loop.
class Game
{
public:
    Game();
    void Run();

private:
    void Update();
    void Draw() const;

    // Order matters: members are created top to bottom,
    // so the window must come first (it calls InitWindow).
    Window        m_window;
    Audio         m_audio;  // creates audio after window creation
    ExitPrompt    m_exitPrompt;
    HighScores    m_highScores;   // Use m_highScores.Submit(level, score) / GetBest(level)
    ScreenManager m_screens;
};