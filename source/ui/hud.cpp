#include "ui/hud.h"
#include "ui/theme.h"
#include "gameplay/shot.h"
#include "core/config.h"
#include "gameplay/match.h"
#include "actors/ball.h"

#include <algorithm>
#include "raylib.h"

// helpers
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

    // The bar under the level, in the theme's colours, with one accent line along its top edge
    void DrawBar(int top)
    {
        DrawRectangle(0, top, Config::DesignWidth, Config::HudHeight, Theme::BackgroundColor());
        DrawRectangle(0, top, Config::DesignWidth, AccentLine, Theme::AccentColor());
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

    // --- Chaos: one player's panel -------------------------------------------
    // What this player is doing right now
    const char* Doing(const Match& match, const Shot& shot, int player)
    {
        if (match.IsSunk(player))     return "In the hole!";
        if (!match.CanShoot(player))  return "Rolling...";
        switch (shot.GetPhase())
        {
        case Shot::Phase::Angle: return "1 Aim";
        case Shot::Phase::Spin:  return "2 Strike";
        default:                 return "3 Power";
        }
    }

    // The number on a dark badge (like the aim line's tip), their strokes, what they're doing,
    // their power, and where their cue will strike (instead of the picture beside the ball)
    void DrawPlayerPanel(const Match& match, const Shot& shot, int player, float left, float width, int top)
    {
        const Color color = match.GetBall(player).GetColor();
        const Color text = Theme::TextColor();
        const Color muted = Theme::MutedColor();

        // Number badge, then strokes
        const Vector2 badge = { left + 34.0f, top + 34.0f };
        const char* number = TextFormat("%i", player + 1);
        DrawCircleV(badge, 20.0f, Fade(BLACK, 0.5f));
        DrawText(number, (int)(badge.x - MeasureText(number, 26) / 2.0f), (int)badge.y - 13, 26, color);

        const int strokes = match.GetStrokes(player);
        const int x = DrawWord(TextFormat("%i", strokes), (int)left + 64, top + 14, 40, text) + 8;
        DrawText(strokes == 1 ? "stroke" : "strokes", x, top + 30, 18, muted);

        // What they're doing, with their power under it
        DrawText(Doing(match, shot, player), (int)left + 20, top + 60, 18, text);

        const float barWidth = width - 120.0f;   // leaves room for the strike picture on the right
        DrawRectangleRounded(Rectangle{ left + 20.0f, top + 84.0f, barWidth, 8.0f }, 1.0f, 6, Fade(text, 0.15f));
        if (shot.GetPower() > 0.0f)
            DrawRectangleRounded(Rectangle{ left + 20.0f, top + 84.0f, barWidth * shot.GetPower(), 8.0f }, 1.0f, 6, color);

        // Where the cue will strike, seen from behind the cue (like phase 2's picture)
        const Vector2 center = { left + width - 50.0f, top + 52.0f };
        const float radius = 30.0f;
        const Vector2 strike = shot.GetStrikeOffset();   // as a fraction of the radius
        DrawCircleV(center, radius, Fade(text, 0.15f));
        DrawCircleLinesV(center, radius, color);
        DrawCircleV(Vector2{ center.x + strike.x * radius, center.y - strike.y * radius }, 6.0f, SKYBLUE);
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
    DrawBar(top);

    DrawScore(level, strokes, best, top);
    DrawPhases(shot.GetPhase(), top);
    DrawKeys(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE), top);   // F11 switches to borderless fullscreen
    DrawShotGauges(shot, top);
}

// The bar split into equal panels, one per player, with a thin line between them
void HUD::DrawChaosStatus(const Match& match, const std::vector<Shot>& shots) const
{
    const int top = Config::PlayAreaHeight;
    DrawBar(top);

    const int count = match.GetPlayerCount();
    const float width = (float)Config::DesignWidth / count;
    for (int p = 0; p < count; ++p)
    {
        const float left = p * width;
        if (p > 0)
            DrawLineEx(Vector2{ left, top + 12.0f }, Vector2{ left, top + Config::HudHeight - 12.0f }, 2.0f, Theme::MutedColor());
        DrawPlayerPanel(match, shots[p], p, left, width, top);
    }
}

void HUD::DrawResult(int strokes, bool newBest) const
{
    const char* result = (strokes == 1) ? "Hole in one!"
        : TextFormat("In the hole in %i strokes!", strokes);
    const char* again = newBest ? "New best!  Press R to play again" : "Press R to play again";
    const int boxWidth = std::max(MeasureText(result, 40), MeasureText(again, 24)) + 60;

    Theme::DrawPanel(Rectangle{ (Config::DesignWidth - boxWidth) / 2.0f, 390, (float)boxWidth, 100 });
    Theme::DrawCentered(result, 410, 40, Theme::AccentColor());
    Theme::DrawCentered(again, 450, 24, Theme::AccentColor());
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
    int boxWidth = std::max(MeasureText(title, 48), MeasureText("Press R to play again", 24));

    for (int p = 0; p < count; ++p)
    {
        boxWidth = std::max(boxWidth, MeasureText(TextFormat("Player %i     %i strokes  *", p + 1, match.GetStrokes(p)), 32));
    }

    boxWidth += 60;
    const float bottom = 370.0f + count * 40 + 20 + 24 + 20;

    Theme::DrawPanel(Rectangle{ (Config::DesignWidth - boxWidth) / 2.0f, 280, (float)boxWidth, bottom - 280 });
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
    if (m_messageTimer > 0.0f) Theme::DrawCenteredBox(m_message, 443, 32, Theme::AccentColor());
}

void HUD::DrawTurn(int player, Color color) const
{
    Theme::DrawCenteredBox(TextFormat("Player %i", player + 1), 20, 32, color);   // players count from 1 on screen
}