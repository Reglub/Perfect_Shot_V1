#pragma once

#include "raylib.h"

// The pool cue drawn behind the puck while the player sets up a shot.
// It only draws; Shot decides where it points, how far it slides sideways
// (where it will strike the puck) and how far it is pulled back (power).
class Cue
{
public:
    explicit Cue(float length = 320.0f, float thickness = 10.0f);

    // puckCenter / puckRadius : the puck being hit
    // direction   : where the puck will travel (length 1); the cue sits on the opposite side
    // sideOffset  : how far the strike point is from the centre line, in pixels
    //               (+ = to the right when looking along the shot, - = to the left, 0 = centre)
    // pullBack    : gap between the cue tip and the puck, in pixels (grows as power is dragged)
    void Draw(Vector2 puckCenter, float puckRadius, Vector2 direction,
        float sideOffset, float pullBack) const;

private:
    float m_length;
    float m_thickness;

    static constexpr float TipGap = 4.0f;   // Small gap so the tip never overlaps the puck at rest
};
