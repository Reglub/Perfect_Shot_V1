#pragma once

#include <string>
#include "raylib.h"

// a clickable button with normal, hover, and pressed states
// based on raylib's textures_sprite_bbton example
// drawn as a colored rectangle with a label until there's button art

class Button
{
public:
	Button(Rectangle bounds, const std::string& label, int fontSize = 20);

	void Update();
	void Draw() const;

	bool WasClicked() const { return m_clicked; } // true for the one frame it was clicked

	void SetLabel(const std::string& label) { m_label = label; }

	Rectangle GetBounds() const { return m_bounds; }

private:
	enum class State {Normal, Hover, Pressed}; // same three states as the example

	Rectangle m_bounds;
	std::string m_label;
	int m_fontSize;

	State m_state = State::Normal;
	bool m_pressStarted = false; // press began on this button (fix ignore drags from elsewhere)
	bool m_clicked = false;
};