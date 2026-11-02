#pragma once

// Handles the "Are you sure you want to exit? and confirmation.
// ESC or the menu's Quit button opens the prompt;
// Yes (or Enter) confirms, No (or ESC) cancels.
class ExitPrompt
{
public:
    ExitPrompt();

    void Update();
    void Draw() const;

	

    bool IsOpen() const { return m_exitRequested; }   // Prompt currently showing
    void Open() { m_exitRequested = true; } // Lets other code (like the Quit button) show the prompt
    bool IsExitConfirmed() const { return m_exitConfirmed; } // Player pressed Y

private:
    bool m_exitRequested = false;
    bool m_exitConfirmed = false;

    // Button clicked in Draw(), handled in Update(). -1 means nothing clicked
    mutable int m_choice = -1;
};