#include "ui/hud.h"
#include "ui/theme.h"
#include "gameplay/shot.h"
#include "core/config.h"
#include "gameplay/match.h"
#include "actors/ball.h"

#include <algorithm>
#include "raylib.h"

namespace
{
    constexpr int Margin = 30;            // space between the hud elements and the screen edges
    constexpr int AccentLine = 4;         // the coloured line along the bar's top edge
    constexpr int GaugesWidth = 400;      // the power and angle gauges on the right, plus the ball with the strike point

    // Draws text and returns the x where the next piece of text should start
    int DrawWord(const char* text, int x, int y, int size, Color color)
    {
        DrawText(text, x, y, size, color);
        return x + MeasureText(text, size);
    }

	// Draws the keys in a small box and the action beside it
    int DrawKey(const char* key, const char* action, int x, int y)
    {
        const int size = 16;
        const int boxWidth = MeasureText(key, size) + 12;
        DrawRectangleLinesEx(Rectangle{ (float)x, (float)y - 3, (float)boxWidth, size + 6.0f }, 2.0f, Theme::MutedColor());
        DrawText(key, x + 6, y, size, Theme::TextColor());
        return DrawWord(action, x + boxWidth + 6, y, size, Theme::MutedColor()) + 18;
    }

    // --- Left: Level and Score ---------------------------------------------
    void DrawScore(int level, int strokes, int best, int top)
    {
        const Color text = Theme::AccentColor();
        const int x = DrawWord(TextFormat("%i", strokes), Margin, top + 20, 64, text) + 18;

        const char* bestText = (best > 0) ? TextFormat("%i", best) : "-";   // "-" until the level has been finished
        DrawText("strokes", x, top + 28, 20, Theme::MutedColor());
        DrawText(TextFormat("Level %i   Best %s", level, bestText), x, top + 54, 20, Theme::MutedColor());
    }

    // --- Centre: Phases ----------------------------------------------------
    void DrawPhases(Shot::Phase phase, int top)
    {
        const Color now = Theme::AccentColor();
        const Color other = Theme::MutedColor();
        const int y = top + 10;

        int x = (Config::DesignWidth - MeasureText("1 Aim  >  2 Strike  >  3 Power", 22)) / 2;
        x = DrawWord("1 Aim", x, y, 22, phase == Shot::Phase::Angle ? now : other);
        x = DrawWord("  >  ", x, y, 22, other);
        x = DrawWord("2 Strike", x, y, 22, phase == Shot::Phase::Spin ? now : other);
        x = DrawWord("  >  ", x, y, 22, other);
        DrawWord("3 Power", x, y, 22, phase == Shot::Phase::Power ? now : other);

        const char* help = "";
        switch (phase)
        {
            case Shot::Phase::Angle: help = "Move to turn the aim line, click to lock"; break;
            case Shot::Phase::Spin:  help = "Move to place the strike point, click to lock"; break;
            case Shot::Phase::Power: help = "Move back from the aim line to add power, click to shoot"; break;
        }
        Theme::DrawCentered(help, top + 40, 18, Theme::TextColor());
    }

    // --- Centre: Controls --------------------------------------------------
    void DrawKeys(bool fullscreen, int top)
    {
        int x = Config::DesignWidth / 2 - 260;   // the row is about 440 pixels wide
        const int y = top + 70;
        x = DrawKey("LMB", "Lock", x, y);
        x = DrawKey("RMB", "Back", x, y);
        x = DrawKey("R", "Restart", x, y);
        x = DrawKey("Esc", "Menu", x, y);
        x = DrawKey("F", "Map", x, y);
        DrawKey("F11", fullscreen ? "Windowed" : "Fullscreen", x, y);
    }

    // --- Right: Shot Gauges ------------------------------------------------
    void DrawShotGauges(const Shot& shot, int top)
    {
        const Color text = Theme::TextColor();
        const float left = (float)(Config::DesignWidth - Margin - GaugesWidth);

        // The ball seen from behind the cue, similar to phase 2
        const Vector2 center = { left + 32.0f, top + 52.0f };
        const float radius = 30.0f;
        const Vector2 strike = shot.GetStrikeOffset();   // as a fraction of the radius
        DrawCircleV(center, radius, Fade(text, 0.15f));
        DrawCircleLinesV(center, radius, Theme::MutedColor());
        DrawCircleV(Vector2{ center.x + strike.x * radius, center.y - strike.y * radius }, 6.0f, SKYBLUE);

        // Power bar: filled to the cue's power; the tick marks what the ball gets after spin's cost
        const float barX = left + 86.0f;
        const float barWidth = Config::DesignWidth - Margin - barX;
        const char* percent = TextFormat("%i%%", (int)(shot.GetPower() * 100.0f));
        DrawText("Power", (int)barX, top + 14, 18, Theme::MutedColor());
        DrawText(percent, (int)(barX + barWidth) - MeasureText(percent, 18), top + 14, 18, text);
        DrawRectangleRounded(Rectangle{ barX, top + 40.0f, barWidth, 12.0f }, 1.0f, 6, Fade(text, 0.15f));
        if (shot.GetPower() > 0.0f)
            DrawRectangleRounded(Rectangle{ barX, top + 40.0f, barWidth * shot.GetPower(), 12.0f }, 1.0f, 6, Theme::AccentColor());
        DrawRectangle((int)(barX + barWidth * shot.GetBallPower()) - 1, top + 36, 3, 20, text);

        DrawText("Angle", (int)barX, top + 66, 18, Theme::MutedColor());
        DrawText(TextFormat("%.0f", shot.GetAngleDegrees()), (int)barX + MeasureText("Angle ", 18), top + 66, 18, text);
    }
}

// Decides which events get a message
void HUD::OnEvent(const Event& event)
{
    if (event.type == EventType::BallHitByBullet)
    {
        m_message = "Hit by the turret!  +1 stroke";
        m_messageTimer = MessageTime;
    }
    else if (event.type == EventType::BallInBlackHole)
    {
        m_message = "Swallowed by the black hole!  Back to the tee";
        m_messageTimer = MessageTime;
    }
}

void HUD::Update(float deltaTime)
{
    if (m_messageTimer > 0.0f) m_messageTimer -= deltaTime;
}

void HUD::DrawStatus(int level, int strokes, int best, const Shot& shot) const
{
    const int top = Config::PlayAreaHeight;

    // The bar under the level, in the theme's colours, with one accent line along its top edge
    DrawRectangle(0, top, Config::DesignWidth, Config::HudHeight, Theme::BackgroundColor());
    DrawRectangle(0, top, Config::DesignWidth, AccentLine, Theme::AccentColor());

    DrawScore(level, strokes, best, top);
    DrawPhases(shot.GetPhase(), top);
    DrawKeys(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE), top);   // F11 switches to borderless fullscreen
    DrawShotGauges(shot, top);
}

void HUD::DrawResult(int strokes, bool newBest) const
{
    const char* result = (strokes == 1) ? "Hole in one!"
        : TextFormat("In the hole in %i strokes!", strokes);
    Theme::DrawCentered(result, 410, 40, Theme::AccentColor());
    Theme::DrawCentered(newBest ? "New best!  Press R to play again" : "Press R to play again",
        450, 24, Theme::AccentColor());
}

// Fewest strokes wins. More than one player can share the lowest score: then it's a tie.
// Each line is in that player's ball colour, and the winning score is marked with a star.
void HUD::DrawScoreboard(const Match& match) const
{
    const int count = match.GetPlayerCount();

    int best = match.GetStrokes(0);
    for (int p = 1; p < count; ++p) best = std::min(best, match.GetStrokes(p));

    int winners = 0;
    int winner = 0;
    for (int p = 0; p < count; ++p)
        if (match.GetStrokes(p) == best) { ++winners; winner = p; }

    const char* title = (winners == 1) ? TextFormat("Player %i wins!", winner + 1) : "It's a tie!";
    Theme::DrawCentered(title, 300, 48, Theme::AccentColor());

    for (int p = 0; p < count; ++p)
    {
        const int strokes = match.GetStrokes(p);
        const char* line = TextFormat("Player %i     %i %s%s", p + 1, strokes,
            strokes == 1 ? "stroke" : "strokes",
            strokes == best ? "  *" : "");
        Theme::DrawCentered(line, 370 + p * 40, 32, match.GetBall(p).GetColor());
    }

    Theme::DrawCentered("Press R to play again", 370 + count * 40 + 20, 24, Theme::AccentColor());
}

void HUD::DrawMessage() const
{
    if (m_messageTimer > 0.0f) Theme::DrawCentered(m_message, 443, 32, Theme::AccentColor());
}

void HUD::DrawTurn(int player, Color color) const
{
    Theme::DrawCentered(TextFormat("Player %i", player + 1), 20, 32, color);   // players count from 1 on screen
}