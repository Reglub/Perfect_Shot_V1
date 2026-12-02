#pragma once

#include "raylib.h"

// one sentence: turns the mouse and gamepads into what a player is doing

// What one player is doing this frame, whatever device they use.
// Plain data: gameplay reads it and never calls raylib's input functions itself.
struct PlayerInput
{
    Vector2 move = { 0, 0 };   // how far to move, in mouse pixels (a stick is turned into the same units)
    bool confirm = false;      // pressed this frame: left click / A
    bool back = false;         // pressed this frame: right click / B
};

namespace Input
{
    constexpr int Mouse = -1;   // a device is Mouse, or a gamepad number from 0 to 3

    PlayerInput Read(int device);   // one device (chaos mode: one per player)
    PlayerInput ReadAll();          // the mouse and every gamepad added together (single player, classic mode)
}
