#include "spinPhysics.h"

#include "raymath.h"
#include <cmath>
#include <algorithm>

namespace
{
    // A solid ball's resistance to spinning (its moment of inertia) is 2/5 m r^2.
    // That's where the 5/2 below comes from: a push at height h gives it 5/2 * h/r as much
    // spin speed (at its surface) as forward speed.
    constexpr float SpinPerPush = 2.5f;

    // The ball's weight divided by the cue's. A pool cue is about 3 times the ball.
    constexpr float BallToCue = 1.0f / 3.0f;
}

namespace spinPhysics
{
    float SpeedFactor(Vector2 offset)
    {
        // Hit at distance d from the centre, the ball gives way more (part of it turns away), so the cue
        // transfers less push. Real physics: (1 + k) / (1 + k + 2.5 d^2), k = ball / cue weight.
        const float d2 = offset.x * offset.x + offset.y * offset.y;
        const float real = (1.0f + BallToCue) / (1.0f + BallToCue + SpinPerPush * d2);

        // SpinCost blends between "free" (1.0) and the real loss
        return 1.0f - SpinCost * (1.0f - real);
    }

    Strike StrikeBall(Vector2 direction, float cueSpeed, Vector2 offset, float radius)
    {
        Strike strike;
        strike.velocity = Vector2Scale(direction, cueSpeed * SpeedFactor(offset));

        // Topspin / backspin: a high hit (offset.y > 0) spins the ball forwards.
        // At 40% above the centre (0.4 * 2.5 = 1) it rolls naturally straight away.
        strike.roll = Vector2Scale(strike.velocity, SpinPerPush * offset.y);

        // Side spin: the push is off the line through the centre, so it twists the ball.
        // Spin = (arm x push) / inertia; 'arm' points from the centre to where the cue hits.
        // (The 2D cross product keeps Box2D's sign convention, whichever way screen y points.)
        const Vector2 right = { -direction.y, direction.x };   // the shot's right-hand side on screen
        const Vector2 arm = Vector2Scale(right, offset.x * radius);
        const float   speed = Vector2Length(strike.velocity);
        const float   cross = arm.x * direction.y - arm.y * direction.x;
        strike.sideSpin = SpinPerPush * speed * cross / (radius * radius);

        return strike;
    }

    void RollOnGround(Vector2& velocity, Vector2& roll, float grip, float rollingFriction, float dt)
    {
        // How the ball's bottom slides over the ground
        const Vector2 slide = Vector2Subtract(velocity, roll);
        const float   slideSpeed = Vector2Length(slide);

        if (slideSpeed > 0.0f)
        {
            // Sliding: friction acts against the slide. It slows the ball by 'grip', and (because of the 5/2)
            // changes the spin 2.5 times as fast, so the gap closes at 3.5 * grip. Never past zero.
            const float   closed = std::min(slideSpeed, (1.0f + SpinPerPush) * grip * dt);
            const Vector2 against = Vector2Scale(slide, 1.0f / slideSpeed);
            velocity = Vector2Subtract(velocity, Vector2Scale(against, closed / (1.0f + SpinPerPush)));
            roll = Vector2Add(roll, Vector2Scale(against, closed * SpinPerPush / (1.0f + SpinPerPush)));

            if (closed < slideSpeed) return;   // still sliding: rolling friction comes later
        }

        // Rolling: the ball and its spin slow down together, without changing direction
        const float speed = Vector2Length(velocity);
        if (speed > 0.0f) velocity = Vector2Scale(velocity, std::max(0.0f, speed - rollingFriction * dt) / speed);
        roll = velocity;
    }
    
    float StartCurve(float sideOffset, float totalTurn, float fadeLength)
    {
        // The curve fades away exponentially over distance, and the turns along the way add up to
        // curve x fadeLength. So to turn totalTurn in all, start at totalTurn / fadeLength.
        return sideOffset * totalTurn / fadeLength;
    }

    float CurveStep(float& curve, float distance, float fadeLength)
    {
        const float turn = curve * distance;
        curve *= expf(-distance / fadeLength);   // after fadeLength pixels, about 37% is left; never quite zero
        return turn;
    }
}