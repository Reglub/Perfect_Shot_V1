#pragma once

#include "raylib.h"

// Difficulty levels for the game. Used to load different styles.
enum class Difficulty
{
	Normal,
	Hard,
	Expert,
	Master
};

namespace Theme
{
	// Loads styles based on the difficulty
	void ApplyTheme(Difficulty difficulty, bool darkMode);

	// Background color of the style
	Color BackgroundColor();

	// Text color of the style
	Color TextColor();

	// Quieter text: labels and things that aren't happening now
	Color MutedColor();

	// Difficulty Color of the style
	Color AccentColor();

	// Draws text centred across the design screen, at height y
	void DrawCentered(const char* text, int y, int fontSize, Color color);

	void DrawPanel(Rectangle Box);

	void DrawCenteredBox(const char* text, int y, int fontSize, Color color);
}