#include "theme.h"

#include <raygui.h>
#include "core/config.h"

namespace
{
	// The names of the theme files, in the same order as the Difficulty enum
	const char* const ThemeName[] = 
	{ 
		"normal", 
		"hard",
		"expert",
		"master" 
	};
}

void Theme::ApplyTheme(Difficulty difficulty, bool darkMode)
{
	// Reset to the default style first to ensure that the new style is applied cleanly
	GuiLoadStyleDefault();

	// Load the new style file
	const char* const path = TextFormat
	("assets/styles/%s_%s.rgs", ThemeName[(int)difficulty], darkMode ? "dark" : "light");

	// Only load the style if the file exists, otherwise the default style will be used
	if (FileExists(path))
	{
		GuiLoadStyle(path);
	}
}

// Retrieve the background color that is stored in the GUI style system
Color Theme::BackgroundColor()
{
	return GetColor(GuiGetStyle(DEFAULT, BACKGROUND_COLOR));
}

Color Theme::TextColor() 
{
	return GetColor(GuiGetStyle(DEFAULT, TEXT_COLOR_NORMAL));
}

Color Theme::MutedColor()
{
	return GetColor(GuiGetStyle(DEFAULT, TEXT_COLOR_DISABLED));
}

Color Theme::AccentColor()
{
	return GetColor(GuiGetStyle(DEFAULT, BORDER_COLOR_NORMAL));
}

void Theme::DrawCentered(const char* text, int y, int fontSize, Color color)
{
	// MeasureText gives the text's width, so (screen width - text width) / 2 centres it
	DrawText(text, (Config::DesignWidth - MeasureText(text, fontSize)) / 2, y, fontSize, color);
}

void Theme::DrawPanel(Rectangle Box)
{
	DrawRectangleRec(Box, Color{ 40, 40, 40, 220 });
	DrawRectangleLinesEx(Box, 3.0f, AccentColor());
}

void Theme::DrawCenteredBox(const char* text, int y, int fontSize, Color color)
{
	const int pad = fontSize / 2;
	const int width = MeasureText(text, fontSize) + 2 * pad;
	DrawPanel(Rectangle{ (float)(Config::DesignWidth - width) / 2, (float)(y - pad), (float)width, (float)(fontSize + 2 * pad) });
	DrawCentered(text, y, fontSize, color);
}
