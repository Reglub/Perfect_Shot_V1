#pragma once

#include "raylib.h"

// one sentence: handles the extra dimension of spin physics in a 2d space, something box2d can't do

// How a cue ball is struck and how it rolls on the ground: the physics Box2D can't do.
// Box2D is 2D, so it only knows spin around the vertical axis (side spin). Topspin and
// backspin spin the ball around a horizontal axis; we track that here as the ball's "roll":
// the velocity its spin would carry it at if it gripped the ground.
//   roll == velocity   rolling naturally
//   roll ahead of it   topspin (follow)
//   roll behind it     backspin (draw)
// Plain maths, no Box2D: pixels, seconds, radians.
namespace spinPhysics
{
    // How much an off-centre hit costs in ball speed: 0 = spin is free, 1 = real physics.
    // (Hitting off-centre, part of the ball turns away from the cue, so the cue pushes it less.)
    constexpr float SpinCost = 0.5f;

    // What the cue gives the ball
    struct Strike
    {
        Vector2 velocity;   // pixels per second
        Vector2 roll;       // topspin / backspin, as a velocity (see above)
        float   sideSpin;   // spin around the vertical axis, radians per second (for Box2D)
    };

    // direction: where the ball goes (length 1). offset: where the cue hits, as a fraction of the radius,
    // seen from behind the cue (x: + right, y: + high). cueSpeed: the ball's speed for a centre hit.
    Strike StrikeBall(Vector2 direction, float cueSpeed, Vector2 offset, float radius);

    // The ball's speed for this strike point, compared with a centre hit (1.0 = centre)
    float SpeedFactor(Vector2 offset);

    // One step of the ball on the ground. While the ball slides (velocity and roll differ), the ground's
    // grip pulls them together; once they match, it rolls and only rolling friction slows it.
    //   grip:            sliding friction, pixels per second, per second
    //   rollingFriction: how fast a rolling ball slows, pixels per second, per second
    void RollOnGround(Vector2& velocity, Vector2& roll, float grip, float rollingFriction, float dt);

    // Side spin bending the path (an exaggerated swerve, for fun). The curve is how fast the path
    // turns, in radians per pixel travelled; + turns right on screen. It fades as the ball travels,
    // so the total turn is curve x fadeLength.
    //   totalTurn:  radians the ball turns in total for a side offset of 1
    float StartCurve(float sideOffset, float totalTurn, float fadeLength);

    // How far the path turns (radians) over 'distance' pixels, and fades 'curve' to match
    float CurveStep(float& curve, float distance, float fadeLength);
}
