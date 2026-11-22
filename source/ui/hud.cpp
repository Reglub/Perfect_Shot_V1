#include "ui/hud.h"
#include "ui/theme.h"
#include "gameplay/shot.h"
#include "core/config.h"

#include "raylib.h"

// Decides which events get a message
void HUD::OnEvent(const Event& event)
{
    if (event.type == EventType::BallHitByBullet)
    {
        m_message = "Hit by the turret!  +1 stroke";
        m_messageTimer = MessageTime;
    }
}

void HUD::Update(float deltaTime)
{
    if (m_messageTimer > 0.0f) m_messageTimer -= deltaTime;
}

void HUD::DrawStatus(int level, int strokes, int best, const Shot& shot) const
{
    // Text in the theme's colour, so it matches the menu
    const Color text = Theme::TextColor();
    const Vector2 strike = shot.GetStrikePoint();

    // strokes and the saved best ("-" until the level has been finished)
    const char* bestText = (best > 0) ? TextFormat("%i", best) : "-";
    DrawText(TextFormat("Level %i     Strokes: %i     Best: %s", level, strokes, bestText), 20, 20, 30, text);
    DrawText(TextFormat("Angle: %.1f     Strike: %+.2f, %+.2f     Power: %i%% (ball %i%%)",
        shot.GetAngleDegrees(), strike.x, strike.y, (int)(shot.GetPower() * 100.0f), (int)(shot.GetBallPower() * 100.0f)),
        20, 60, 24, text);

    // Instructions at the bottom of the screen, in a smaller font
    const char* help = "";
    switch (shot.GetPhase())
    {
    case Shot::Phase::Angle: help = "1. Aim: move the mouse, click to lock"; break;
    case Shot::Phase::Spin:  help = "2. Strike point: move over the ball picture, click to lock  (right-click: back)"; break;
    case Shot::Phase::Power: help = "3. Power: drag the cue back and release (right-click: back)"; break;
    }
    DrawText(TextFormat("%s", help), 20, Config::DesignHeight - 40, 20, text);

	// F11 toggles between windowed and fullscreen, and the text changes depending on which mode you're in
    const bool fullscreen = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    DrawText(fullscreen ? "R: restart   Escape: menu   F11: windowed"
                        : "R: restart   Escape: menu   F11: fullscreen",
                        1150, Config::DesignHeight - 40, 20, text);
}
    

void HUD::DrawResult(int strokes, bool newBest) const
{
    const char* result = (strokes == 1) ? "Hole in one!"
        : TextFormat("In the hole in %i strokes!", strokes);
    Theme::DrawCentered(result, 410, 40, Theme::AccentColor());
    Theme::DrawCentered(newBest ? "New best!  Press R to play again" : "Press R to play again",
        450, 24, Theme::AccentColor());
}

void HUD::DrawMessage() const
{
    if (m_messageTimer > 0.0f) Theme::DrawCentered(m_message, 443, 32, Theme::AccentColor());
}