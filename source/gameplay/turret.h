#pragma once

#include "raylib.h"

// A turret placed in a level that turns to face a target (the puck).
// For now it only aims; seeing, firing and bullets come later.
class Turret
{
public:
    Turret(Vector2 position, float baseRadius = 25.0f, float barrelLength = 40.0f);

    void AimAt(Vector2 target);   // Point the barrel at a position
    void Draw() const;

    Vector2 GetPosition() const { return m_position; }
    float   GetAngle() const { return m_angle; }   // Radians, 0 = facing right
    Vector2 GetBarrelTip() const;                      // Where bullets will spawn

private:
    Vector2 m_position;
    float   m_baseRadius;
    float   m_barrelLength;
    float   m_angle = 0.0f;
};