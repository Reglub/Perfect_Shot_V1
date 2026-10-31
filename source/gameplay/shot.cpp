#include "shot.h"
#include "puck.h"

#include "raymath.h"

Shot::Shot(float maxSpeed)
    : m_maxSpeed(maxSpeed)
{
}

bool Shot::Update(Puck& puck)
{
    // Can't aim while the puck is still moving
    if (Vector2Length(puck.GetVelocity()) > 0.0f) { m_aiming = false; return false; }

    const Vector2 mouse = GetMousePosition();
    const Vector2 pull = Vector2Subtract(puck.GetPosition(), mouse);   // Opposite of the drag

    // Start aiming only if the press lands on the puck (from shapes_ball_physics)
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        Vector2Length(pull) <= puck.GetRadius())
    {
        m_aiming = true;
    }

    // Mouse wheel adjusts power (from core_input_mouse_wheel)
    SetPower(m_power + GetMouseWheelMove() * WheelStep);

    if (!m_aiming) return false;

    // While dragging, aim away from the mouse
    const bool farEnough = Vector2Length(pull) >= MinDragDistance;
    if (farEnough) m_direction = Vector2Normalize(pull);

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        m_aiming = false;
        if (farEnough && m_power > 0.0f) { Fire(puck); return true; }
    }
    return false;
}

void Shot::Fire(Puck& puck) const
{
    puck.Launch(Vector2Scale(m_direction, m_maxSpeed * m_power));
}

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

void Shot::SetPower(float power)
{
    m_power = Clamp(power, 0.0f, 1.0f);
}

void Shot::Draw(const Puck& puck) const
{
    const Vector2 center = puck.GetPosition();
    const float   r = puck.GetRadius();

    // Power ring around the puck, filling clockwise from the top (from shapes_ring_drawing)
    DrawRing(center, r + 6.0f, r + 10.0f, -90.0f, -90.0f + 360.0f * m_power, 36, Fade(MAROON, 0.6f));

    // Aim line while aiming; longer = more power
    if (m_aiming)
    {
        const float   length = r + 40.0f + 120.0f * m_power;
        const Vector2 end = Vector2Add(center, Vector2Scale(m_direction, length));
        DrawLineEx(center, end, 3.0f, DARKGRAY);
    }
}