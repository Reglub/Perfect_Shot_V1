#pragma once

#include "actor.h"

// The ball the player hits. The world moves it while it's in play.
class Ball : public Actor
{
public:
    explicit Ball(Vector2 position, float radius = 20.0f, Color color = MAROON);

    void Draw() const override;
    Collision GetCollision() const override;   // a circle that physics moves

    Vector2 GetVelocity() const { return m_velocity; }   // pixels per second
    float   GetRadius() const { return m_radius; }
    Color   GetColor() const { return m_color; }
    bool    IsInPlay() const { return m_inPlay; }     // rolling after a shot (not resting, not sunk)

private:
    friend class Match;   // only the match launches, moves and stops the ball

    Vector2 m_velocity = { 0, 0 };
    float   m_radius;
    Color   m_color;
    bool    m_inPlay = false;
};