#pragma once

#include "actor.h"

// The colour of a channel, so a key and the doors it opens look the same
inline Color ChannelColor(int channel)
{
    const Color colors[] = { GOLD, SKYBLUE, RED, LIME };
    return colors[(channel - 1 + 4) % 4];
}

// Picked up when the ball touches it. Announces which channel it opens, then disappears.
class Key : public Actor, public EventListener
{
public:
    Key(Vector2 center, float radius, int channel);

    void Tick(float dt) override;                  // checks for the ball touching it
    void Draw() const override;
    void OnEvent(const Event& event) override;     // which actor is the ball

private:
    float m_radius;                  // the key's size in radius
    int m_channel;
    std::vector<const Actor*> m_pawns;   // every ball, learned from PawnSpawned
};