#include "shot.h"
#include "ball.h"
#include "raymath.h"
#include <cmath>

// namespace with no name means its contents are only visible in this file, they are helper functions for Shot.cpp
namespace
{
    // Like raylib's DrawLineDashed, but with a thickness (DrawLineDashed is always 1 px).
    // Walks from start to end, drawing a dash, skipping a gap, and so on.
    void DrawThickDashedLine(Vector2 start, Vector2 end, float dash, float gap,
        float thickness, Color color)
    {
        const float   length = Vector2Distance(start, end);
        const Vector2 direction = Vector2Normalize(Vector2Subtract(end, start));

        for (float d = 0.0f; d < length; d += dash + gap)
        {
            const float   dashEnd = fminf(d + dash, length);   // Last dash may be cut short
            const Vector2 a = Vector2Add(start, Vector2Scale(direction, d));
            const Vector2 b = Vector2Add(start, Vector2Scale(direction, dashEnd));
            DrawLineEx(a, b, thickness, color);
        }
    }
}

Shot::Shot(float maxSpeed)
    : m_maxSpeed(maxSpeed)
{
}

//------------------------------------------------------------------------------------
// Update: one phase at a time
//------------------------------------------------------------------------------------
bool Shot::Update(Ball& ball)
{
    // Can't aim while the ball is still moving
    if (Vector2Length(ball.GetVelocity()) > 0.0f) { m_dragging = false; return false; }

    // Right-click: back one phase (cancels a drag in progress)
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
    {
        m_dragging = false;
        if (m_phase == Phase::Power)     m_phase = Phase::Spin;
        else if (m_phase == Phase::Spin) m_phase = Phase::Angle;
        return false;
    }

    switch (m_phase)
    {
    case Phase::Angle: UpdateAngle(ball); return false;
    case Phase::Spin:  UpdateSpin(ball);  return false;
    case Phase::Power: return UpdatePower(ball);
    }
    return false;
}

// Phase 1: aim toward the mouse
void Shot::UpdateAngle(const Ball& ball)
{
	// Only follow the mouse when it is not on top of the ball, so the player 
    // can click to lock the angle without it jumping around
    const Vector2 toMouse = Vector2Subtract(GetMousePosition(), ball.GetPosition());
    if (Vector2Length(toMouse) > ball.GetRadius())
        m_direction = Vector2Normalize(toMouse);

    // Click locks the angle
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        m_phase = Phase::Spin;
}

// Phase 2: slide the cue sideways to choose the strike point
void Shot::UpdateSpin(const Ball& ball)
{
    // "Right" when looking along the shot (screen y points down)
    const Vector2 side = { -m_direction.y, m_direction.x };

    // How far the mouse is to the side of the aim line: the dot product measures the
    // mouse's distance along 'side' and ignores how far forward or back it is
    if (Vector2Length(GetMouseDelta()) > 0.0f)
    {
        const Vector2 toMouse = Vector2Subtract(GetMousePosition(), ball.GetPosition());
        const float   sideways = Vector2DotProduct(toMouse, side);
        SetSpin(sideways / (ball.GetRadius() * MaxSpinOffset));   // Furthest strike point = 1
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        m_phase = Phase::Power;
}

// Phase 3: drag the cue back, release to strike
bool Shot::UpdatePower(Ball& ball)
{
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        m_dragging = true;
        m_dragStart = GetMousePosition();
        SetPower(0.0f);   // A new drag starts from nothing
    }

    if (m_dragging)
    {
        // Only movement BACKWARDS along the aim line counts: the dot product with the
        // shot direction is negative when the mouse moves back, so flip its sign
        const Vector2 moved = Vector2Subtract(GetMousePosition(), m_dragStart);
        const float   pull = -Vector2DotProduct(moved, m_direction);
        SetPower(pull / MaxPull);   // SetPower clamps to 0..1

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        {
            m_dragging = false;
            if (m_power > 0.0f) { Fire(ball); return true; }
        }
    }
    return false;
}

void Shot::Fire(Ball& ball) const
{
    ball.Launch(Vector2Scale(m_direction, m_maxSpeed * m_power));
    // TODO (spin physics): pass m_spin to the ball once spin is added there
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

void Shot::SetAngleDegrees(float degrees)
{
    const float radians = degrees * DEG2RAD;
    m_direction = Vector2{ cosf(radians), -sinf(radians) };   // Screen y points down
}

void Shot::SetSpin(float spin)
{
    m_spin = Clamp(spin, -1.0f, 1.0f);
}

void Shot::SetPower(float power)
{
    m_power = Clamp(power, 0.0f, 1.0f);
}

float Shot::SideOffset(const Ball& ball) const
{
    return m_spin * ball.GetRadius() * MaxSpinOffset;
}

//------------------------------------------------------------------------------------
// Draw
//------------------------------------------------------------------------------------
void Shot::Draw(const Ball& ball) const
{
    const Vector2 center = ball.GetPosition();
    const float   r = ball.GetRadius();

    // Aim line: dashed, from the ball's edge forward
    const Vector2 start = Vector2Add(center, Vector2Scale(m_direction, r + 4.0f));
    const Vector2 end = Vector2Add(center, Vector2Scale(m_direction, r + AimLineLength));
    DrawThickDashedLine(start, end, 10.0f, 8.0f, 3.0f, Fade(ball.GetColor(), m_phase == Phase::Angle ? 1.0f : 0.5f));

    // Power ring around the ball in phase 3, filling clockwise from the top
    // (from shapes_ring_drawing)
    if (m_phase == Phase::Power)
        DrawRing(center, r + 6.0f, r + 10.0f, -90.0f, -90.0f + 360.0f * m_power, 36, Fade(ball.GetColor(), 0.6f));

    // The cue: centred in phase 1, slid sideways from phase 2, pulled back by power in phase 3
    const float side = (m_phase == Phase::Angle) ? 0.0f : SideOffset(ball);
    const float pull = (m_phase == Phase::Power) ? m_power * MaxPull : 0.0f;
    m_cue.Draw(center, r, m_direction, side, pull);
}