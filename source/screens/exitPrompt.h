#pragma once

#include "screen.h"

// one sentence: asks the player to confirm quitting. Yes (or Enter) quits, No (or Escape) closes it.

// The message box is from raylib's example library.

class ExitPrompt : public Screen
{
public:
    ScreenRequest Tick() override;
    void Draw() const override;
    ScreenRequest Gui() override;
    bool IsOverlay() const override { return true; }   // the screen below stays visible, frozen
};
