#pragma once

// Handles the "Are you sure you want to exit? [Y/N]" confirmation.
// ESC or the window's X button opens the prompt; Y confirms, N cancels.
class ExitPrompt
{
public:
    ExitPrompt();

    void Update();
    void Draw() const;

    bool IsOpen() const { return m_exitRequested; }   // Prompt currently showing
    bool IsExitConfirmed() const { return m_exitConfirmed; } // Player pressed Y

private:
    bool m_exitRequested = false;
    bool m_exitConfirmed = false;
};