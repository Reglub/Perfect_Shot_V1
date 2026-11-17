#pragma once

#include "actor.h"

// The target. It announces when the ball rolls into it.
class Hole : public Actor
{
public:
    Hole(Vector2 center, float radius);

    void Tick(float dt, World& world) override;   // checks for the ball arriving
    void Draw() const override;

private:
    float m_radius;
    bool  m_ballInside = false;   // so the arrival is announced once, not every step
};
