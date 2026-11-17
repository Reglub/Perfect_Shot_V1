#include "turret.h"
#include "gameplay/world.h"
#include "ball.h"
#include "bullet.h"

#include <cmath>

Turret::Turret(Vector2 position, float baseRadius, float barrelLength)
    : Actor(position), m_baseRadius(baseRadius), m_barrelLength(barrelLength)
{
}

void Turret::Tick(float dt, World& world)
{
    const Ball* ball = world.GetBall();
    if (ball == nullptr) return;

    // Angle from the turret to the ball (same maths as the following-eyes example)
    const Vector2 to = { ball->GetPosition().x - GetPosition().x, ball->GetPosition().y - GetPosition().y };
    SetAngle(std::atan2(to.y, to.x));

    // Only fire while the ball rolls; start the schedule again for the next shot
    if (!ball->IsInPlay())
    {
        m_shotTime = 0.0f;
        m_nextFire = FirstShotDelay;
        return;
    }

    m_shotTime += dt;
    if (m_shotTime >= m_nextFire)
    {
        world.Spawn<Bullet>(GetBarrelTip(), GetAngle(), BulletSpeed);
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