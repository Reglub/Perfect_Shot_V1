#pragma once

#include <vector>
#include "raylib.h"

// one sentence: a fading "comet tail" behind the ball

// based on raylib's shapes_mouse_trail example
// call AddPoint() once per frame with the current position, then Draw()

class Trail
{
public:
	explicit Trail(int maxLength = 30, float radius = 15.0f, Color color = SKYBLUE);

	void AddPoint(Vector2 position);
	void Clear() { m_points.clear(); }
	void Draw() const;

private:
	std::vector<Vector2> m_points; // Newest first, oldest last
	int m_maxLength;
	float m_radius;
	Color m_color;
};