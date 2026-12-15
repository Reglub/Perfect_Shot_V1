#pragma once

#include "raylib.h"

#include "core/input.h"

// one sentence: handles the three phases of the shot

class Ball;
class GameCamera;

// Setting up and taking a shot with the pool cue, in three phases (mouse or gamepad):
//   1. Angle : move around the ball to aim; click to lock.
//   2. Spin  : an enlarged, see-through picture of the ball pops up beside it;
//              move to choose where the cue strikes; click to lock.
//   3. Power : move back and forth to adjust power; click to shoot.
// Right-click goes back one phase.

class Shot
{
public:
    enum class Phase { Angle, Spin, Power };


    // Returns true on the frame the ball was fired.
    bool Update(const Ball& ball, const PlayerInput& input);
    void Draw(const Ball& ball) const;                                 // aim line, power ring, cue (in the level)
    void DrawPopup(const Ball& ball, const GameCamera& camera) const;  // phase 2's ball picture (on the screen, over everything)

    // Ready for the next shot: back to phase 1, striking the centre (no spin)
    void Reset() { m_phase = Phase::Angle; m_strike = { 0.0f, 0.0f }; }

	Phase GetPhase() const { return m_phase; }
    float GetAngleDegrees() const;              // 0 = right, 90 = up
    Vector2 GetStrikePoint() const { return m_strike; }  // x: -1 left, 1 right, y: -1 low, 1 high
    Vector2 GetStrikeOffset() const;                     // the same point as a fraction of the ball's radius
    float GetPower() const { return m_power; }   // 0.0 to 1.0: how hard the cue moves
    float GetBallPower() const;                  // what the ball gets after spin's cost (= power for a centre hit)
    Vector2 GetDirection() const { return m_direction; }   // unit vector the ball will travel


private:
    void SetStrikePoint(Vector2 strike);
    void SetPower(float power);

    void UpdateAngle(const PlayerInput& input);
    void UpdateSpin(const PlayerInput& input);
    bool UpdatePower(const PlayerInput& input);

	float SideOffset(const Ball& ball) const;   // How far from the centre the cue will strike

    Vector2 PopupCenter(const Ball& ball, const GameCamera& camera) const;   // where the picture is, on screen

    Vector2 m_direction = { 1.0f, 0.0f };   // Unit vector the ball will travel
    Vector2 m_strike = { 0.0f, 0.0f };   // Where the cue strikes; (0, 0) = dead centre
    float   m_power = 0.5f;
	Phase m_phase = Phase::Angle;


	static constexpr float MaxPull = 150.0f;            // How far back the cue can be pulled (pixels) for 100% power
	static constexpr float MaxSpinOffset = 0.8f;        // furthest strike point from the centre of the ball, as a fraction of the ball's radius

	static constexpr float AimLineLength = 220.0f;      // how far in pixels the aim line extends from the ball
    static constexpr float AimLineWidth = 3.0f;         // Pixels

    static constexpr float AimSensitivity = 0.5f;       // how far the aim dot moves per pixel of mouse movement
    static constexpr float StrikeSensitivity = 0.01f;   // strike-point travel per pixel

    static constexpr float PopupRadius = 70.0f;         // Size of the enlarged ball picture
    static constexpr float PopupGap = 40.0f;            // Space between the real ball and the picture
    static constexpr float PopupMargin = 8.0f;          // Keep the picture this far inside the screen edges
    static constexpr float PopupOpacity = 0.7f;         // See-through, so the level shows behind it
};
