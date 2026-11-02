#include "trail.h"

Trail::Trail(int maxLength, float radius, Color color) 
	: m_maxLength(maxLength), m_radius(radius), m_color(color) 
{
	m_points.reserve(maxLength);
}

void Trail::AddPoint(Vector2 position)
{
	// Newest position goes at the front; the oldest drops off the end
	m_points.insert(m_points.begin(), position);

	if ((int)m_points.size() > m_maxLength) 
		m_points.pop_back();
}

void Trail::Draw() const
{
	// Draw oldest first so newer points sit on top
	for (int i = (int)m_points.size() - 1; i >= 0; i--)
	{
		// Relative strength: near 1.0 for new points, near 0.0 for old ones
		const float ratio = (float)(m_maxLength - i) / m_maxLength;

		// Older points are more transparent (alpha 0.5 to 1.0) and smaller
		DrawCircleV(m_points[i], m_radius * ratio, Fade(m_color, ratio * 0.5f + 0.5f));
	}
}