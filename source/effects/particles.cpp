#include "particles.h"
#include "core/config.h"

#include <algorithm>
#include <cmath>

void Particles::Burst(Vector2 position, int count, Color color, float maxSpeed, float radius, float lifetime) {

	for (int i = 0; i < count; i++) {
		// random direction and speed (same idea as the example's EmitParticle)
		const float direction = (float)GetRandomValue(0, 359) * DEG2RAD;
		const float speed = maxSpeed * (float)GetRandomValue(20, 100) / 100.0f;

		Particle p;
		p.position = position;
		p.velocity = Vector2{ speed * cosf(direction), speed * sinf(direction) };
		p.startRadius = radius;
		p.radius = radius;
		p.color = color;
		p.age = 0.0f;

		// slightly different lifetimes so they don't all vanish at once
		p.lifetime = lifetime * (float)GetRandomValue(70, 100) / 100.0f;

		m_particles.push_back(p);
	}
}

void Particles::Update(float deltaTime) {
	const float width = (float)Config::DesignWidth;
	const float height = (float)Config::DesignHeight;

	for (Particle& p : m_particles)
	{
		p.age += deltaTime;
		p.position.x += p.velocity.x * deltaTime;
		p.position.y += p.velocity.y * deltaTime;

		// shrink and fade as it ages (1.0 = new, 0.0 = gone)

		const float remaining = std::max(0.0f, 1.0f - p.age / p.lifetime);
		p.radius = p.startRadius * remaining;
		p.color.a = (unsigned char)(255.0f * remaining);
	}

	// remove particles that have faded out or left the screen
	m_particles.erase(
		std::remove_if(m_particles.begin(), m_particles.end(), [&](const Particle& p) {
			return p.age >= p.lifetime || p.position.x < -p.radius || p.position.x > width + p.radius || p.position.y < -p.radius || p.position.y > height + p.radius;
			}), m_particles.end());
}

void Particles::Draw() const
{
	for (const Particle& p : m_particles)
		DrawCircleV(p.position, p.radius, p.color);
}

