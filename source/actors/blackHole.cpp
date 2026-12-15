#include "blackHole.h"

#include "core/config.h"

#include "raymath.h"
#include <algorithm>
#include <cmath>

BlackHole::BlackHole(Vector2 center, float size)
    : Actor(center), m_radius(size* Config::BlackHoleCoreSize), m_pullRadius(size)
{
}

void BlackHole::OnEvent(const Event& event)
{
    if (event.type == EventType::PawnSpawned) m_pawns.push_back(event.actor);
}

void BlackHole::Tick(float dt)
{
    m_time += dt;

    // A ball is swallowed once its centre is inside the radius. Announced once, when it enters;
    // the match decides what it means.
    std::vector<const Actor*> inside;
    for (const Actor* pawn : m_pawns)
    {
        if (!CheckCollisionPointCircle(pawn->GetPosition(), GetPosition(), m_radius)) continue;
        inside.push_back(pawn);

        const bool wasInside = std::find(m_inside.begin(), m_inside.end(), pawn) != m_inside.end();
        if (!wasInside) Emit(Event{ EventType::BallInBlackHole, pawn->GetPosition(), 0.0f, 0.0f, pawn });
    }
    m_inside = std::move(inside);
}

// Toward the centre: gentle at the edge of the pull, climbing steeply near the core, like gravity.
// (Real gravity grows without limit near the centre and would fling the ball; this stays predictable.)
Vector2 BlackHole::PullAt(Vector2 point) const
{
    const Vector2 toCenter = Vector2Subtract(GetPosition(), point);
    const float distance = Vector2Length(toCenter);
    if (distance >= m_pullRadius || distance < 0.001f) return Vector2{ 0, 0 };

    // 0 at the edge of the pull, 1 at the edge of the core (and inside it)
    const float closeness = Clamp((m_pullRadius - distance) / (m_pullRadius - m_radius), 0.0f, 1.0f);

    // Squared: stays gentle in the outer part, then climbs fast near the core
    const float strength = Lerp(Config::BlackHoleEdgePull, Config::BlackHoleCorePull, closeness * closeness);
    return Vector2Scale(toCenter, strength / distance);   // toCenter / distance is the direction
}

void BlackHole::Draw() const
{
    const Vector2 center = GetPosition();

    // The whole pull area, lightly tinted, so you can see where the danger is
    DrawCircleV(center, m_pullRadius, Fade(PURPLE, 0.08f));

    // The edge of the pull: a thick ring that gently pulses (from shapes_ring_drawing).
    // A dark ring underneath keeps it visible on any surface, like the aim line's outline.
    const float pulse = 0.5f + 0.5f * sinf(m_time * PulseSpeed);   // 0 to 1 and back
    DrawRing(center, m_pullRadius - EdgeWidth - 1.5f, m_pullRadius + 1.5f, 0.0f, 360.0f, 64, Fade(BLACK, 0.3f));
    DrawRing(center, m_pullRadius - EdgeWidth, m_pullRadius, 0.0f, 360.0f, 64, Fade(VIOLET, 0.4f + 0.4f * pulse));

    // A soft glow around the core: see-through circles stacked from wide to narrow, so it's
    // brightest at the middle and fades out toward the edge
    for (int ring = 0; ring < GlowRings; ++ring)
    {
        const float radius = m_radius * (GlowSize - (GlowSize - 1.0f) * ring / GlowRings);
        DrawCircleV(center, radius, Fade(PURPLE, 0.08f));
    }

    // Dots spiralling inward along a few arms: each dot starts at the edge, falls toward the centre and
    // starts again. The arms are spread evenly around the circle, and each arm's dots evenly along the fall.
    // A dot's angle comes from how far along its fall it is, so the spiral keeps the same shape forever;
    // only the whole pattern turns, steadily.
    const float fall = m_pullRadius - m_radius;
    const int perArm = DotCount / SpiralArms;
    for (int i = 0; i < DotCount; ++i)
    {
        const int arm = i % SpiralArms;    // which arm this dot is on
        const int step = i / SpiralArms;   // where along that arm
        const float travelled = fmodf(m_time * DotFallSpeed + fall * step / perArm, fall);
        const float progress = travelled / fall;   // 0 at the edge, 1 at the centre
        const float distance = m_pullRadius - travelled;
        const float curl = logf(m_pullRadius / distance) / logf(m_pullRadius / m_radius);   // 0 at the edge, 1 at the centre
        const float angle = 2.0f * PI * arm / SpiralArms + m_time * DotSpeed + SpiralTurns * 2.0f * PI * curl;
        const Vector2 dot = { center.x + cosf(angle) * distance, center.y + sinf(angle) * distance };
        const float size = 1.2f + 2.4f * progress;                                  // small at the edge, bigger inside
        const Color color = ColorLerp(VIOLET, Color{ 255, 240, 255, 255 }, progress * progress);   // violet to nearly white
        DrawCircleV(dot, size, Fade(color, fminf(1.0f, progress * 1.6f)));         // fades in quickly at the edge
    }

    // The black hole itself
    DrawCircleV(center, m_radius, BLACK);
    DrawCircleLinesV(center, m_radius + 2.0f, PURPLE);
}
