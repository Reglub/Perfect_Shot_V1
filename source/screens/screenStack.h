#pragma once

#include "screen.h"

#include <memory>
#include <vector>

// one sentence: keeps the open screens and ticks the top one.

class ScreenStack
{
public:
    void Push(std::unique_ptr<Screen> screen) { m_screens.push_back(std::move(screen)); }

    void Tick();   // tick the top screen and do what it asks
    void Draw();   // draw every visible screen, bottom to top; only the top one can be clicked

    bool IsEmpty() const { return m_screens.empty(); }
    bool TopIsOverlay() const { return !m_screens.empty() && m_screens.back()->IsOverlay(); }
	bool TopShowCursor() const { return !m_screens.empty() && m_screens.back()->ShowCursor(); }

private:
    void Apply(ScreenRequest request);

    std::vector<std::unique_ptr<Screen>> m_screens;   // back() is the top
};