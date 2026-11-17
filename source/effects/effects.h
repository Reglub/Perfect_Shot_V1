#pragma once

#include "core/event.h"
#include "effects/trail.h"
#include "effects/particles.h"

// Shows the trail and bursts for what happened in the game.
class Effects : public EventListener
{
public:
    void OnEvent(const Event& event) override;   // bursts, and trail resets

    void FollowBall(Vector2 position);   // add a trail point at the ball (once per fixed step)
    void Update(float deltaTime);        // fade the bursts
    void Clear();                        // remove everything (new level)

    void DrawTrail() const;    // drawn under the ball
    void DrawBursts() const;   // drawn over everything

private:
    Trail     m_trail;       // tail behind the ball
    Particles m_particles;   // bursts on a win or a hit
};
