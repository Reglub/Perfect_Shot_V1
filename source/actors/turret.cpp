#include "turret.h"

#include <cmath>

Turret::Turret(Vector2 position, float baseRadius, float barrelLength)
    : Actor(position), m_baseRadius(baseRadius), m_barrelLength(barrelLength)
{
}

void Turret::OnEvent(const Event& event)
{
    switch (event.type)
    {
    case EventType::PawnSpawned:
        if (m_target == nullptr) m_target = event.actor;   // the first ball (parked: turrets aren't in multiplayer levels)
        break;

    case EventType::ShotFired:   // start the schedule from the moment of the shot
        m_firing = true;
        m_shotTime = 0.0f;
        m_nextFire = FirstShotDelay;
        break;

    case EventType::ShotEnded:
        m_firing = false;
        break;

    default:
        break;
    }
}

void Turret::Tick(float dt)
{
    // Angle from the turret to the target (same maths as the following-eyes example)
    if (m_target != nullptr)
    {
        const Vector2 to = { m_target->GetPosition().x - GetPosition().x, m_target->GetPosition().y - GetPosition().y };
        SetAngle(std::atan2(to.y, to.x));
    }

    if (!m_firing) return;

    m_shotTime += dt;
    if (m_shotTime >= m_nextFire)
    {
        Emit(Event{ EventType::TurretFired, GetBarrelTip(), BulletSpeed, GetAngle() });
        m_nextFire += FireInterval;
    }
}

Vector2 Turret::GetBarrelTip() const
{
    // A point barrelLength away from the centre, in the direction the turret faces
    return Vector2{
        GetPosition().x + m_barrelLength * std::cos(GetAngle()),
        GetPosition().y + m_barrelLength * std::sin(GetAngle())
    };
}

void Turret::Draw() const
{
    DrawLineEx(GetPosition(), GetBarrelTip(), 10.0f, DARKGRAY);   // Barrel
    DrawCircleV(GetPosition(), m_baseRadius, GRAY);               // Base
    DrawCircleV(GetPosition(), m_baseRadius * 0.4f, DARKGRAY);    // Centre cap
}

Collision Turret::GetCollision() const
{
    Collision collision;
    collision.type = BodyType::Static;
    collision.shape.kind = CollisionShape::Kind::Circle;
    collision.shape.radius = m_baseRadius;
    return collision;
}