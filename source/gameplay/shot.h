#pragma once

#include "raylib.h"

class Puck;

// Aiming and firing the puck.
//   Press on the puck, drag back to aim (slingshot style), release to shoot.
//   Mouse wheel sets power (kept between shots).
// Angle and power can also be set directly (e.g. from typed input later).
class Shot
{
public:
    explicit Shot(float maxSpeed = 1600.0f);   // Puck speed at 100% power, pixels/second

    // Returns true on the frame the puck was fired
    bool Update(Puck& puck);
    void Draw(const Puck& puck) const;

    bool  IsAiming() const { return m_aiming; }
    float GetAngleDegrees() const;              // 0 = right, 90 = up
    float GetPower() const { return m_power; }   // 0.0 to 1.0

    void SetAngleDegrees(float degrees);
    void SetPower(float power);

private:
    void Fire(Puck& puck) const;

    float   m_maxSpeed;
    Vector2 m_direction = { 1.0f, 0.0f };   // Unit vector the puck will travel
    float   m_power = 0.5f;
    bool    m_aiming = false;

    static constexpr float MinDragDistance = 10.0f;   // Shorter drags cancel the shot
    static constexpr float WheelStep = 0.05f;   // Power change per wheel notch
};
