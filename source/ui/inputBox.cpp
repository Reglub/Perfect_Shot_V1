#include "inputbox.h"

#include <algorithm>
#include <cstdlib>
#include <cstdio>

InputBox::InputBox(Rectangle bounds, float minValue, float maxValue, int maxDecimals)
    : m_bounds(bounds), m_minValue(minValue), m_maxValue(maxValue), m_maxDecimals(maxDecimals)
{
    SetValue(minValue);
}

void InputBox::SetValue(float value)
{
    value = std::max(m_minValue, std::min(value, m_maxValue));

    // Round to the allowed decimals, so the value always matches what's shown
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.*f", m_maxDecimals, value);
    m_text = buffer;
    m_value = std::strtof(buffer, nullptr);
}

void InputBox::Commit()
{
    // Empty or just "." means nothing valid was typed: keep the old value
    if (!m_text.empty() && m_text != ".") SetValue(std::strtof(m_text.c_str(), nullptr));
    else SetValue(m_value);

    m_active = false;
    m_submitted = true;
}

// Only digits, one '.', and no more decimals than allowed
bool InputBox::CanAccept(int key) const
{
    if (m_text.size() >= MaxChars) return false;

    const size_t dot = m_text.find('.');

    if (key == '.') return m_maxDecimals > 0 && dot == std::string::npos;

    if (key >= '0' && key <= '9')
    {
        if (dot == std::string::npos) return true;
        return (int)(m_text.size() - dot - 1) < m_maxDecimals;
    }
    return false;
}

void InputBox::Update()
{
    m_submitted = false;

    // Show the text cursor (I-beam) while hovering; only change it when hover changes,
    // so several boxes on screen don't fight over the cursor
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), m_bounds);
    if (hovered != m_hovered) SetMouseCursor(hovered ? MOUSE_CURSOR_IBEAM : MOUSE_CURSOR_DEFAULT);
    m_hovered = hovered;

    // Click inside to start typing, click outside to confirm
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (hovered && !m_active) { m_active = true; m_text.clear(); }
        else if (!hovered && m_active) Commit();
    }

    if (!m_active) return;

    // Read every character typed this frame
    int key = GetCharPressed();
    while (key > 0)
    {
        if (CanAccept(key)) m_text += (char)key;
        key = GetCharPressed();
    }

    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !m_text.empty())
        m_text.pop_back();

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) Commit();
}

void InputBox::Draw() const
{
    const int x = (int)m_bounds.x, y = (int)m_bounds.y;
    const int w = (int)m_bounds.width, h = (int)m_bounds.height;
    const int fontSize = h - 16;

    DrawRectangleRec(m_bounds, LIGHTGRAY);
    DrawRectangleLines(x, y, w, h, m_active ? RED : DARKGRAY);
    DrawText(m_text.c_str(), x + 6, y + 8, fontSize, MAROON);

    // Blinking cursor while typing (twice a second)
    if (m_active && ((int)(GetTime() * 2.0) % 2 == 0))
        DrawText("_", x + 8 + MeasureText(m_text.c_str(), fontSize), y + 8, fontSize, MAROON);
}