#include "shot.h"

#include "actors/ball.h"
#include "core/config.h"
#include "core/gameCamera.h"
#include "physics/spinPhysics.h"

#include "raymath.h"
#include <cmath>

// namespace with no name means its contents are only visible in this file, they are helper functions for Shot.cpp
namespace
{
    // The pool cue, drawn behind the ball while the player sets up a shot
    constexpr float CueLength = 320.0f;
    constexpr float CueThickness = 10.0f;
    constexpr float CueTipGap = 4.0f;   // Small gap so the tip never overlaps the ball at rest
    constexpr float CueBand = 12.0f;        // the player-coloured band where the shaft meets the butt

    constexpr float OutlineExtra = 3.0f;    // the dark outline under the aim line is this much thicker
    constexpr float TipGap = 16.0f;         // the player's number sits this far past the end of the aim line
    constexpr float TipBadge = 12.0f;       // radius of the dark circle behind it
    constexpr int   TipSize = 20;           // font size of the number

    constexpr float PathStep = 3.0f;   // the aim line's path is worked out in steps this long, pixels

    // ballCenter / ballRadius : the ball being hit
    // direction   : where the ball will travel (length 1); the cue sits on the opposite side
    // sideOffset  : how far the strike point is from the centre line, in pixels
    //               (+ = to the right when looking along the shot, - = to the left, 0 = centre)
    // pullBack    : gap between the cue tip and the ball, in pixels (grows as power is dragged)
    void DrawCue(Vector2 ballCenter, float ballRadius, Vector2 direction, float sideOffset, float pullBack, Color band)
    {
        // "Right" when looking along the shot: the direction turned 90 degrees.
        // (Screen y points down, so (-y, x) is the right-hand side.)
        const Vector2 side = { -direction.y, direction.x };

        // Keep the strike point on the ball: never further out than its edge
        const float offset = Clamp(sideOffset, -ballRadius, ballRadius);

        // Where the tip touches the ball's edge: slide sideways by 'offset', then back to the edge.
        // Pythagoras: at sideways distance 'offset', the edge is sqrt(r^2 - offset^2) behind the centre.
        const float   behind = sqrtf(ballRadius * ballRadius - offset * offset);
        const Vector2 contact = Vector2Subtract(Vector2Add(ballCenter, Vector2Scale(side, offset)),
            Vector2Scale(direction, behind));

        // The tip sits a little further back, plus however far the cue is pulled
        const Vector2 tip = Vector2Subtract(contact, Vector2Scale(direction, CueTipGap + pullBack));

        // raylib's DrawRectanglePro draws a rotated rectangle:
        //   - the rectangle's (x, y) is where its 'origin' point is placed (here: the tip)
        //   - origin { CueLength, thickness / 2 } is the middle of the rectangle's far end,
        //     so the rectangle stretches BACKWARDS from the tip
        //   - rotation (in degrees) turns it around that origin to match the shot direction
        const float rotation = atan2f(direction.y, direction.x) * RAD2DEG;
        const float half = CueThickness / 2.0f;

        // Shaft (light wood), full length
        DrawRectanglePro(Rectangle{ tip.x, tip.y, CueLength, CueThickness },
            Vector2{ CueLength, half }, rotation, BEIGE);

        // Butt (dark wood): the back 35% of the cue, drawn over the shaft
        const float butt = CueLength * 0.35f;
        DrawRectanglePro(Rectangle{ tip.x, tip.y, butt, CueThickness },
            Vector2{ CueLength, half }, rotation, DARKBROWN);

        // The player's colour: a short band on the shaft, just in front of the butt
        DrawRectanglePro(Rectangle{ tip.x, tip.y, CueBand, CueThickness },
            Vector2{ CueLength - butt + CueBand, half }, rotation, band);

        // Chalked tip: a short blue piece at the very front
        const float chalk = 8.0f;
        DrawRectanglePro(Rectangle{ tip.x, tip.y, chalk, CueThickness },
            Vector2{ chalk, half }, rotation, SKYBLUE);
    }
    
    // The points the ball will pass through on flat ground: walks from the ball's centre, turning
    // with the same CurveStep the match uses, so the line and the real ball bend the same way.
    // Only the part between 'from' and 'to' pixels along the path is kept.
    std::vector<Vector2> CurvedPath(Vector2 center, Vector2 direction, float curve, float from, float to)
    {
        std::vector<Vector2> points;
        Vector2 position = center;
        for (float travelled = 0.0f; travelled < to; travelled += PathStep)
        {
            if (travelled >= from) points.push_back(position);
            direction = Vector2Rotate(direction, spinPhysics::CurveStep(curve, PathStep, Config::SpinCurveLength));
            position = Vector2Add(position, Vector2Scale(direction, PathStep));
        }
        points.push_back(position);   // the exact end
        return points;
    }
    
    // Like raylib's DrawLineDashed, but thick and along a path: each short piece is drawn
    // only if it falls in a dash (not a gap), measured by distance along the path
    void DrawDashedPath(const std::vector<Vector2>& path, float dash, float gap, float thickness, Color color)
    {
        float along = 0.0f;
        for (size_t i = 1; i < path.size(); ++i)
        {
            if (fmodf(along, dash + gap) < dash) DrawLineEx(path[i - 1], path[i], thickness, color);
            along += Vector2Distance(path[i - 1], path[i]);
        }
    }
}

//------------------------------------------------------------------------------------
// Update: one phase at a time
//------------------------------------------------------------------------------------

bool Shot::Update(const Ball& ball, const PlayerInput& input)
{
    // Can't aim while the ball is still moving
    if (Vector2Length(ball.GetVelocity()) > 0.0f) return false;

    // Back (right-click / B): back one phase (cancels a drag in progress)
    if (input.back)
    {
        if (m_phase == Phase::Power)     m_phase = Phase::Spin;
        else if (m_phase == Phase::Spin) m_phase = Phase::Angle;
        return false;
    }

    switch (m_phase)
    {
    case Phase::Angle: UpdateAngle(input); return false;
    case Phase::Spin:  UpdateSpin(input);  return false;
    case Phase::Power: return UpdatePower(input);
    }
    return false;
}

// Phase 1: movement pushes the end of the aim line, so the aim follows it round the ball
void Shot::UpdateAngle(const PlayerInput& input)
{
    const Vector2 aim = Vector2Add(Vector2Scale(m_direction, AimLineLength), Vector2Scale(input.move, AimSensitivity));
    if (Vector2Length(aim) > 0.0f) m_direction = Vector2Normalize(aim);

    if (input.confirm) m_phase = Phase::Spin;   // locks the angle
}

// Phase 2: movement slides the strike point over the ball picture
void Shot::UpdateSpin(const PlayerInput& input)
{
    // Screen y points down, but "up" on the picture means a high hit, so flip y
    SetStrikePoint(Vector2{ m_strike.x + input.move.x * StrikeSensitivity,
                            m_strike.y - input.move.y * StrikeSensitivity });   // SetStrikePoint keeps it inside the circle

    if (input.confirm) m_phase = Phase::Power;   // locks the strike point
}

// Phase 3: pull the cue back, confirm to strike
bool Shot::UpdatePower(const PlayerInput& input)
{
    // Only movement BACKWARDS along the aim line counts: the dot product with the
    // shot direction is negative when moving back, so flip its sign
    const float pull = -Vector2DotProduct(input.move, m_direction);
    SetPower(m_power + pull / MaxPull);   // SetPower clamps to 0..1

    return input.confirm && m_power > 0.0f;
}


//------------------------------------------------------------------------------------
// Values
//------------------------------------------------------------------------------------

float Shot::GetAngleDegrees() const
{
    // From shapes_vector_angle: up is positive. Wrap into 0..360
    const float degrees = Vector2LineAngle(Vector2Zero(), m_direction) * RAD2DEG;
    return fmodf(degrees + 360.0f, 360.0f);
}

void Shot::SetStrikePoint(Vector2 strike)
{
    // Keep it inside the unit circle: if it's further than 1 from the centre,
    // shrink it back onto the edge in the same direction
    if (Vector2Length(strike) > 1.0f) strike = Vector2Normalize(strike);

    // "+ 0.0f" turns -0 into 0, so the HUD never shows "-0.00"
    m_strike = Vector2{ strike.x + 0.0f, strike.y + 0.0f };
}

void Shot::SetPower(float power)
{
    m_power = Clamp(power, 0.0f, 1.0f);
}

Vector2 Shot::GetStrikeOffset() const
{
    return Vector2Scale(m_strike, MaxSpinOffset);
}

float Shot::GetBallPower() const
{
    return m_power * spinPhysics::SpeedFactor(GetStrikeOffset());
}

float Shot::SideOffset(const Ball& ball) const
{
    return m_strike.x * ball.GetRadius() * MaxSpinOffset;
}

Vector2 Shot::PopupCenter(const Ball& ball, const GameCamera& camera) const
{
    const Vector2 b = camera.ToScreen(ball.GetPosition());   // the ball, on screen

    // Ball in the left half of the screen -> picture to its right, and vice versa,
    // so the picture always sits toward the middle where there's room
    const float side = (b.x < Config::DesignWidth / 2.0f) ? 1.0f : -1.0f;
    const float distance = ball.GetRadius() * camera.GetZoom() + PopupGap + PopupRadius;

    // Level with the ball, then nudged to stay fully on screen
    const float edge = PopupRadius + PopupMargin;
    return Vector2{
        Clamp(b.x + side * distance, edge, Config::DesignWidth - edge),
        Clamp(b.y,                   edge, Config::PlayAreaHeight - edge)
    };
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------

void Shot::DrawPopup(const Ball& ball, const GameCamera& camera) const
{
    if (m_phase != Phase::Spin) return;   // only in phase 2

    const Vector2 c = PopupCenter(ball, camera);
    const float   usable = PopupRadius * MaxSpinOffset;

    // The enlarged ball, see-through so the level shows behind it
    DrawCircleV(c, PopupRadius, Fade(ball.GetColor(), PopupOpacity * 0.6f));
    DrawCircleLinesV(c, PopupRadius, Fade(RAYWHITE, PopupOpacity));

    // Faint crosshair through the centre, and the limit of where the cue can strike
    DrawLineV(Vector2{ c.x - PopupRadius, c.y }, Vector2{ c.x + PopupRadius, c.y }, Fade(RAYWHITE, 0.35f));
    DrawLineV(Vector2{ c.x, c.y - PopupRadius }, Vector2{ c.x, c.y + PopupRadius }, Fade(RAYWHITE, 0.35f));
    DrawCircleLinesV(c, usable, Fade(RAYWHITE, 0.25f));

    // The strike dot (blue like the chalked cue tip). y flips back: a high hit is drawn up.
    const Vector2 dot = { c.x + m_strike.x * usable, c.y - m_strike.y * usable };
    DrawCircleV(dot, 7.0f, SKYBLUE);
    DrawCircleLinesV(dot, 7.0f, DARKBLUE);
}


void Shot::Draw(const Ball& ball) const
{
    const Vector2 center = ball.GetPosition();
    const float   r = ball.GetRadius();

    // Aim line: dashed, bending the way side spin will curve the ball. It shortens as the strike
    // point moves off-centre, showing how much of the shot's speed the spin will cost.
    const float length = AimLineLength * spinPhysics::SpeedFactor(GetStrikeOffset());
    const float curve = spinPhysics::StartCurve(GetStrikeOffset().x, Config::SpinCurveTurn * DEG2RAD, Config::SpinCurveLength);
    const std::vector<Vector2> path = CurvedPath(center, m_direction, curve, r + 4.0f, r + length);

    DrawDashedPath(path, 10.0f, 8.0f, AimLineWidth + OutlineExtra, Fade(BLACK, 0.5f));
    DrawDashedPath(path, 10.0f, 8.0f, AimLineWidth, Fade(ball.GetColor(), m_phase == Phase::Angle ? 1.0f : 0.5f));

    // The player's number just past the end of the line, in the direction the line ends up pointing
    const Vector2 end = path.back();
    const Vector2 endDirection = Vector2Normalize(Vector2Subtract(end, path[path.size() - 2]));
    const Vector2 tip = Vector2Add(end, Vector2Scale(endDirection, TipGap));
    const char* number = TextFormat("%i", ball.GetPlayer() + 1);
    DrawCircleV(tip, TipBadge, Fade(BLACK, 0.5f));
    DrawText(number, (int)(tip.x - MeasureText(number, TipSize) / 2.0f), (int)(tip.y - TipSize / 2.0f), TipSize, ball.GetColor());

    // Power ring around the ball in phase 3, filling clockwise from the top
    // (from shapes_ring_drawing)
    if (m_phase == Phase::Power)
        DrawRing(center, r + 6.0f, r + 10.0f, -90.0f, -90.0f + 360.0f * m_power, 36, Fade(ball.GetColor(), 0.6f));

    // The cue: centred in phase 1, slid sideways from phase 2, pulled back by power in phase 3
    const float side = (m_phase == Phase::Angle) ? 0.0f : SideOffset(ball);
    const float pull = (m_phase == Phase::Power) ? m_power * MaxPull : 0.0f;
    DrawCue(center, r, m_direction, side, pull, ball.GetColor());
}