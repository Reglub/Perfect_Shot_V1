#include "key.h"

Key::Key(Vector2 center, float radius, int channel)
    : Actor(center), m_radius(radius), m_channel(channel)
{
}

void Key::OnEvent(const Event& event)
{
    if (event.type == EventType::PawnSpawned) m_pawns.push_back(event.actor);
}

void Key::Tick(float)
{
    if (IsDestroyed()) return;

    // Picked up once a ball's centre is over the key
    for (const Actor* pawn : m_pawns)
    {
        if (!CheckCollisionPointCircle(pawn->GetPosition(), GetPosition(), m_radius)) continue;

        Emit(Event{ EventType::KeyCollected, GetPosition(), 0.0f, 0.0f, pawn, m_channel });
        Destroy();   // the match removes it at the end of the step
        return;
    }
}

void Key::Draw() const
{
    // A simple key: a ring for the handle and a bar with a tooth
    const Vector2 p = GetPosition();
    const float s = m_radius / 18.0f;
    const Color color = ChannelColor(m_channel);
    DrawRing(Vector2{ p.x - 8 * s, p.y }, 4 * s, 8 * s, 0.0f, 360.0f, 24, color);
    DrawRectangleV(Vector2{ p.x, p.y - 2 * s }, Vector2{ 14 * s, 4 * s }, color);
    DrawRectangleV(Vector2{ p.x + 9 * s, p.y + 2 * s }, Vector2{ 4 * s, 5 * s }, color);
}