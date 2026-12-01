#include "door.h"
#include "key.h"   // for ChannelColor

#include "raymath.h"

#include <cmath>

Door::Door(Rectangle size, int channel, Vector2 openOffset, float openTime)
    : Actor(Vector2{ size.x + size.width / 2.0f, size.y + size.height / 2.0f })   // stored by its centre, like Obstacle
    , m_channel(channel)
    , m_halfSize{ size.width / 2.0f, size.height / 2.0f }
    , m_closedPosition(GetPosition())
    , m_openOffset(openOffset)
    , m_openTime(openTime)
{
}

void Door::OnEvent(const Event& event)
{
    if (event.type == EventType::KeyCollected && event.channel == m_channel) m_opening = true;
}

void Door::Tick(float dt)
{
    if (!m_opening || m_progress >= 1.0f) return;

    // Slide from closed to open, starting and stopping gently (smoothstep)
    m_progress = fminf(m_progress + dt / m_openTime, 1.0f);
    const float eased = m_progress * m_progress * (3.0f - 2.0f * m_progress);
    SetPosition(Vector2Add(m_closedPosition, Vector2Scale(m_openOffset, eased)));
}

void Door::Draw() const
{
    const Vector2 c = GetPosition();
    const Rectangle r = { c.x - m_halfSize.x, c.y - m_halfSize.y, m_halfSize.x * 2.0f, m_halfSize.y * 2.0f };
    DrawRectangleRec(r, DARKGRAY);
    DrawRectangleLinesEx(r, 4.0f, ChannelColor(m_channel));   // the edge shows which key opens it
}

Collision Door::GetCollision() const
{
    // Kinematic even while closed: the match moves the body to wherever the door is each step
    Collision collision;
    collision.type = BodyType::Kinematic;
    collision.shape.kind = CollisionShape::Kind::Box;
    collision.shape.halfSize = m_halfSize;
    return collision;
}