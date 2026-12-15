#pragma once

#include "actor.h"

// forward declaration
class Ball;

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

    std::vector<const Ball*> m_pawns;    // every ball, learned from PawnSpawned
    std::vector<const Ball*> m_inside;   // balls in the hole, so each arrival is announced once
};