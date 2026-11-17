#include "cue.h"
#include "raymath.h"
#include <cmath>

Cue::Cue(float length, float thickness)
    : m_length(length), m_thickness(thickness)
{
}

void Cue::Draw(Vector2 ballCenter, float ballRadius, Vector2 direction,
    float sideOffset, float pullBack) const
{
    // "Right" when looking along the shot: the direction turned 90 degrees.
    // (Screen y points down, so (-y, x) is the right-hand side.)
    const Vector2 side = { -direction.y, direction.x };

    // Keep the strike point on the ball: never further out than its edge
    const float offset = Clamp(sideOffset, -ballRadius, ballRadius);

    // Where the tip touches the ball's edge: slide sideways by 'offset', then back to the edge.
    // Pythagoras: at sideways distance 'offset', the edge is sqrt(r^2 - offset^2) behind the centre.
    const float   behind = sqrtf(ballRadius * ballRadius - offset * offset);
    const Vector2 contact = Vector2Subtract(Vector2Add(ballCenter, Vector2Scale(side, offset)),
        Vector2Scale(direction, behind));

    // The tip sits a little further back, plus however far the cue is pulled
    const Vector2 tip = Vector2Subtract(contact, Vector2Scale(direction, TipGap + pullBack));

    // raylib's DrawRectanglePro draws a rotated rectangle:
    //   - the rectangle's (x, y) is where its 'origin' point is placed (here: the tip)
    //   - origin { m_length, thickness / 2 } is the middle of the rectangle's far end,
    //     so the rectangle stretches BACKWARDS from the tip
    //   - rotation (in degrees) turns it around that origin to match the shot direction
    const float rotation = atan2f(direction.y, direction.x) * RAD2DEG;
    const float half = m_thickness / 2.0f;

    // Shaft (light wood), full length
    DrawRectanglePro(Rectangle{ tip.x, tip.y, m_length, m_thickness },
        Vector2{ m_length, half }, rotation, BEIGE);

    // Butt (dark wood): the back 35% of the cue, drawn over the shaft
    const float butt = m_length * 0.35f;
    DrawRectanglePro(Rectangle{ tip.x, tip.y, butt, m_thickness },
        Vector2{ m_length, half }, rotation, DARKBROWN);

    // Chalked tip: a short blue piece at the very front
    const float chalk = 8.0f;
    DrawRectanglePro(Rectangle{ tip.x, tip.y, chalk, m_thickness },
        Vector2{ chalk, half }, rotation, SKYBLUE);
}