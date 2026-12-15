#pragma once

#include "actor.h"

// Pulls the ball toward its centre, and swallows it
// Dots circling inside the pull radius show how far the pull reaches
class BlackHole : public Actor, public EventListener
{
public:
    BlackHole(Vector2 center, float size);          // size: how far the pull reaches, pixels

    void    Tick(float dt) override;                // turns the dots, and swallows the ball at the centre
    void    Draw() const override;
    Vector2 PullAt(Vector2 point) const override;   // toward the centre, strongest near it
    void    OnEvent(const Event& event) override;

private:
    float m_radius;        // the ball is swallowed inside this
    float m_pullRadius;    // the pull reaches this far
    float m_time = 0.0f;   // seconds, for turning the dots

    std::vector<const Actor*> m_pawns;    // every ball, learned from PawnSpawned
    std::vector<const Actor*> m_inside;   // the balls swallowed last step, so each swallow is announced once

    static constexpr int   DotCount = 160;
    static constexpr float DotSpeed = 1.0f;       // the whole pattern turns this fast, radians per second
    static constexpr float SpiralTurns = 0.5f;    // how many times a dot circles the centre on its way in
    static constexpr int   SpiralArms = 8;        // dots fall in along this many arms, evenly around the circle
    static_assert(DotCount % SpiralArms == 0, "every arm needs the same number of dots");

    static constexpr int   GlowRings = 8;         // how many see-through circles make the glow
    static constexpr float GlowSize = 2.2f;       // how far the glow reaches, as a multiple of the radius

    static constexpr float EdgeWidth = 3.0f;      // thickness of the ring at the edge of the pull, pixels
    static constexpr float PulseSpeed = 3.0f;     // how fast the ring pulses, radians per second

    static constexpr float DotFallSpeed = 40.0f;  // how fast the dots spiral inward, pixels per second
};