#pragma once

#include <cstddef>
#include <array>
#include "raylib.h"

// Named controls, so game code asks "was Restart pressed?" instead of "was R pressed?".
// Keys can be changed one action at a time (e.g. from a controls menu later).
// Based on raylib's core_input_actions example.
// NOTE: ESC is not an action here; it stays with the exit prompt.

// From core_input_actions: the list of actions (ActionType), with this game's actions
enum class Action
{
    Restart,
    Shoot,
    AimLeft,
    AimRight,
    PowerUp,
    PowerDown,
    Confirm,

    Count   // Keep last: number of actions
};

class Input
{
public:
    Input();   // Starts with the default keys

    // From core_input_actions: IsActionPressed / IsActionDown / IsActionReleased
    bool IsPressed(Action action) const;    // True for the one frame the key goes down
    bool IsDown(Action action) const;       // True every frame the key is held
    bool IsReleased(Action action) const;   // True for the one frame the key comes up

    void SetKey(Action action, int key);    // Rebind one action, e.g. SetKey(Action::Restart, KEY_T)
    int  GetKey(Action action) const;

    void SetDefaults();                     // From core_input_actions: SetActionsDefault

private:
    // From core_input_actions: table of which key each action uses (actionInputs)
    std::array<int, (size_t)Action::Count> m_keys = {};
};