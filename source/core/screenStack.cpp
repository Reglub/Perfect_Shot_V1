#include "core/screenStack.h"
#include "external/raygui.h"

void ScreenStack::Tick()
{
    if (m_screens.empty()) return;
    Apply(m_screens.back()->Tick());
}

void ScreenStack::Draw()
{
    if (m_screens.empty()) return;

    // Go down from the top past every overlay, to find the lowest screen that shows
    size_t first = m_screens.size() - 1;
    while (first > 0 && m_screens[first]->IsOverlay()) --first;

    ScreenRequest request;
    for (size_t i = first; i < m_screens.size(); ++i)
    {
        const bool isTop = (i == m_screens.size() - 1);

        if (!isTop) GuiLock();   // screens under the top one can't be clicked
        m_screens[i]->Draw();
        ScreenRequest clicked = m_screens[i]->Gui();
        if (isTop) request = std::move(clicked);
        GuiUnlock();
    }

    // Act on the click only after everything has been drawn
    Apply(std::move(request));
}

void ScreenStack::Apply(ScreenRequest request)
{
    switch (request.action)
    {
    case ScreenRequest::Action::Stay:    break;
    case ScreenRequest::Action::Push:    m_screens.push_back(std::move(request.next)); break;
    case ScreenRequest::Action::Pop:     m_screens.pop_back(); break;
    case ScreenRequest::Action::Replace: m_screens.back() = std::move(request.next); break;
    case ScreenRequest::Action::Quit:    m_screens.clear(); break;
    }
}