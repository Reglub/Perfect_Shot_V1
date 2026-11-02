#include "button.h"

Button::Button(Rectangle bounds, const std::string& label, int fontSize) : m_bounds(bounds), m_label(label), m_fontSize(fontSize) {}

void Button::Update()
{
	m_clicked = false;

	const bool over = CheckCollisionPointRec(GetMousePosition(), m_bounds);

	// only a press that starts on the button can turn into a click
	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) m_pressStarted = over;

	// check button state
	if (over)
	{
		if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && m_pressStarted)
			m_state = State::Pressed;
		else m_state = State::Hover;

		// click happens on release, so dragging off the button cancels it
		if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && m_pressStarted)
			m_clicked = true;
	}
	else m_state = State::Normal;

	if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) m_pressStarted = false;
}

void Button::Draw() const {
	// One colour per state - like the example's 3 frame sprite
	Color fill = LIGHTGRAY;
	if (m_state == State::Hover) fill = SKYBLUE;
	if (m_state == State::Pressed) fill = BLUE;

	DrawRectangleRec(m_bounds, fill);
	DrawRectangleLinesEx(m_bounds, 2.0f, DARKGRAY);

	// Centre the label
	const int textWidth = MeasureText(m_label.c_str(), m_fontSize);
	const int x = (int)(m_bounds.x + (m_bounds.width - textWidth) / 2.0f);
	const int y = (int)(m_bounds.y + (m_bounds.height - m_fontSize) / 2.0f);
	DrawText(m_label.c_str(), x, y, m_fontSize, DARKGRAY);
}