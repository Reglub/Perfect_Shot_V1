#pragma once

#include "core/event.h"

class Shot;

// Shows the match's text and messages.
class HUD : public EventListener
{
public:
    void OnEvent(const Event& event) override;   // short messages, e.g. after a penalty

    void Update(float deltaTime);   // counts the message down
    void Clear();                   // new level: no message

    void DrawStatus(int level, int strokes, int best, const Shot& shot) const;   // top lines and help text
    void DrawResult(int strokes, bool newBest) const;                            // the win text
    void DrawMessage() const;                                                    // the short message, if one is showing

private:
    // a short message on screen, shown for MessageTime seconds
    const char* m_message = "";
    float m_messageTimer = 0.0f;
    static constexpr float MessageTime = 2.0f;
};