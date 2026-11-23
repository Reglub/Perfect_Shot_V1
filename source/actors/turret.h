#pragma once

#include "actor.h"

// Turns to face the ball, and fires at it while it rolls.
// The schedule starts again with every shot, so the same shot always plays out the same.
class Turret : public Actor, public EventListener
{
public:
    explicit Turret(Vector2 position, float baseRadius = 50.0f, float barrelLength = 80.0f);

    void Tick(float dt) override;                  // aims, then fires on schedule
    void Draw() const override;
    Collision GetCollision() const override;       // its base: a circle that never moves
    void OnEvent(const Event& event) override;     // who to aim at, and when to fire

private:
    Vector2 GetBarrelTip() const;   // where bullets appear

    float m_baseRadius;
    float m_barrelLength;

    const Actor* m_target = nullptr;      // the player's ball, learned from PawnSpawned
    bool  m_firing = false;               // a shot is in play
    float m_shotTime = 0.0f;              // seconds since the shot
    float m_nextFire = FirstShotDelay;    // when to fire next

    // (these values were used to test level 1)
    static constexpr float FirstShotDelay = 0.8f;   // seconds from the shot to the first bullet
    static constexpr float FireInterval = 1.2f;     // seconds between bullets
    static constexpr float BulletSpeed = 500.0f;    // pixels per second
};