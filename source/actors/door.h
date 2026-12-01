#pragma once

#include "actor.h"

// A wall that slides out of the way, once, when a key on its channel is picked up
class Door : public Actor, public EventListener
{
public:
    // x y width height: where it stands closed. openOffset: how far it slides. openTime: how long that takes.
    Door(Rectangle size, int channel, Vector2 openOffset, float openTime);

    void Tick(float dt) override;                  // slides while opening
    void Draw() const override;
    Collision GetCollision() const override;       // a box that moves, so the wall moves with it
	void OnEvent(const Event& event) override;     // starts opening when its key is collected

private:
    int     m_channel;
    Vector2 m_halfSize;
    Vector2 m_closedPosition;   // its centre when closed
    Vector2 m_openOffset;
    float   m_openTime;         // seconds

    bool  m_opening = false;
    float m_progress = 0.0f;    // 0 = closed, 1 = fully open
};
