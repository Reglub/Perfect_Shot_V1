#pragma once

#include <vector>
#include "raylib.h"

// One-off bursts of particles that spray out, srink and fade
// will be used when the ball sinks or gets destroyed
// based on raylib's shapes_simple_particles example
// purely visual: randomness here never affects gameplay

class Particles
{
public:
	// spray count particles out from a position
	void Burst(Vector2 position, int count = 30, Color color = GOLD, float maxSpeed = 120.0f, float radius = 6.0f, float lifetime = 0.8f);

	void Update(float deltaTime);
	void Draw() const;

	void Clear() { m_particles.clear(); }
	bool isEmpty() const { return m_particles.empty(); }

private:

	struct Particle {
		Vector2 position;
		Vector2 velocity; // pixels per second
		float startRadius;
		float radius;
		Color color;
		float age; // seconds alive
		float lifetime; // seconds until it disappears
	};
	
	std::vector<Particle> m_particles;

};