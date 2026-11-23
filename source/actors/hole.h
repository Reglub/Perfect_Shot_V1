#pragma once

#include "actor.h"

// The target. It announces when the ball drops in.
class Hole : public Actor, public EventListener
{
public:
    Hole(Vector2 center, float radius);

    void Tick(float dt) override;                  // checks for the ball arriving
    void Draw() const override;
    void OnEvent(const Event& event) override;     // which actor is the ball, and whether it's rolling

private:
    float m_radius;

    const Actor* m_pawn = nullptr;   // the player's ball, learned from PawnSpawned
    bool m_shotInPlay = false;
    bool m_pawnInside = false;       // so the arrival is announced once, not every step
};