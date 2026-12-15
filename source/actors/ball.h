#pragma once

#include "actor.h"

// The ball the player hits. Physics moves it; the ball notices when it has stopped
class Ball : public Actor
{
public:
    explicit Ball(Vector2 position, int player = 0, float radius = 20.0f);

    void Tick(float dt) override;              // announces BallStopped when it's slow enough
    void Draw() const override;
    Collision GetCollision() const override;   // a circle that physics moves

    Vector2 GetVelocity() const { return m_velocity; }   // pixels per second
    Vector2 GetRoll() const { return m_roll; }           // topspin / backspin (see physics/ballPhysics.h)
    float   GetRadius() const { return m_radius; }
    Color   GetColor() const { return m_color; }
    int     GetPlayer() const { return m_player; }    // 0 = player 1
    bool    IsInPlay() const { return m_inPlay; }     // rolling after a shot (not resting, not sunk)
    // Not rolling after a shot, and not being pushed (compared squared, so no square root is needed)
    bool    IsStill() const { return !m_inPlay && m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y < StopSpeed * StopSpeed; }

private:
    friend class Match;   // only the match launches, moves and stops the ball

    Vector2 m_velocity = { 0, 0 };
    Vector2 m_roll = { 0, 0 };
    float   m_curve = 0.0f;    // side spin bending the path, radians per pixel travelled (+ = turns right)
    int     m_player;
    float   m_radius;
    Color   m_color;
    bool    m_inPlay = false;
    float   m_slowTime = 0.0f;   // seconds it has been slower than StopSpeed in a row
    static constexpr float StopSpeed = 1.0f;   // slower than this counts as stopped, pixels/second
    static constexpr float StopTime = 0.1f;    // seconds
};