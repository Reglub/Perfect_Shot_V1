#pragma once

#include "actor.h"

// The target. It announces when the ball drops in.
class Hole : public Actor, public EventListener
{
public:
    Hole(Vector2 center, float radius);

    void Tick(float dt) override;                  // checks for the ball arriving
    void Draw() const override;
    void OnEvent(const Event& event) override;     // learns which actors are balls

private:
    float m_radius;

    std::vector<const Actor*> m_pawns;    // every ball, learned from PawnSpawned
    std::vector<const Actor*> m_inside;   // the balls over the hole last step, so each arrival is announced once
};