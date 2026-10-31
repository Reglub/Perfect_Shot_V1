#pragma once

#include <string>
#include "raylib.h"

// A box the player can click and type a number into (e.g. shot angle or power).
// Click to start typing, Enter or click elsewhere to confirm.
// Only accepts valid numbers, and keeps the value within [minValue, maxValue].
class InputBox
{
public:
    InputBox(Rectangle bounds, float minValue, float maxValue, int maxDecimals = 1);

    void Update();
    void Draw() const;

    bool  IsActive() const { return m_active; }      // Currently being typed in
    bool  WasSubmitted() const { return m_submitted; }   // True for the one frame a value was confirmed
    float GetValue() const { return m_value; }

    void SetValue(float value);   // E.g. update the box when aiming with the mouse

private:
    void Commit();                // Turn the typed text into a value
    bool CanAccept(int key) const;

    Rectangle   m_bounds;
    float       m_minValue;
    float       m_maxValue;
    int         m_maxDecimals;

    std::string m_text;
    float       m_value = 0.0f;
    bool        m_active = false;
    bool        m_hovered = false;
    bool        m_submitted = false;

    static constexpr size_t MaxChars = 6;   // e.g. "359.9"
};