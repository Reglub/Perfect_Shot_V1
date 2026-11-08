#pragma once

#include "raylib.h"
#include "cue.h"

class Puck;

// Aiming and firing the puck.
//   Press on the puck, drag back to aim (slingshot style), release to shoot.
//   Mouse wheel sets power (kept between shots).
// Angle and power can also be set directly (e.g. from typed input later).
class Shot
{
public:
    enum class Phase { Angle, Spin, Power };

    explicit Shot(float maxSpeed = 1600.0f);   // Puck speed at 100% power, pixels/second

    // Returns true on the frame the puck was fired
    bool Update(Puck& puck);
    void Draw(const Puck& puck) const;

    // back to phase 1 on reset
    void ResetPhase() {
        m_phase = Phase::Angle; m_dragging = false;
    }

	Phase GetPhase() const { return m_phase; }
    float GetAngleDegrees() const;              // 0 = right, 90 = up
	float GetSpin() const { return m_spin; }     // -1 = far left, 0 = none, 1 = far right
    float GetPower() const { return m_power; }   // 0.0 to 1.0

    void SetAngleDegrees(float degrees);
	void SetSpin(float spin);
    void SetPower(float power);

private:
	void UpdateAngle(const Puck& puck); 
	void UpdateSpin(const Puck& puck);
	bool UpdatePower(Puck& puck); // true when fired

    void Fire(Puck& puck) const;
	float SideOffset(const Puck& puck) const;   // How far from the centre the cue will strike

    float   m_maxSpeed;
    Vector2 m_direction = { 1.0f, 0.0f };   // Unit vector the puck will travel
    float   m_spin = 0.0f;
    float   m_power = 0.5f;
	Phase m_phase = Phase::Angle;


	bool m_dragging = false;   // true while the mouse is held down on the puck
	Vector2 m_dragStart = { 0.0f, 0.0f };   // Where the mouse was pressed down on the puck

	Cue m_cue;

	static constexpr float MaxPull = 150.0f;   // How far back the cue can be pulled (pixels) for 100% power
	static constexpr float MaxSpinOffset = 0.8f;   // furthest strike point from the centre of the puck, as a fraction of the puck's radius
	static constexpr float AimLineLength = 220.0f; // how far in pixels the aim line extends from the puck
};
