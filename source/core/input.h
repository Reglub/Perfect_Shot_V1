#pragma once

#include <cstddef>
#include <array>
#include "raylib.h"

// Named controls, so game code asks "was Restart pressed?" instead of "was R pressed?".
// Keys can be changed one action at a time (e.g. from a controls menu later).
// Based on raylib's core_input_actions example.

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
    // Starts with the default keys
    Input();   

    // From core_input_actions: IsActionPressed / IsActionDown / IsActionReleased
    bool IsPressed(Action action) const;    // True for the one frame the key goes down
    bool IsDown(Action action) const;       // True every frame the key is held
    bool IsReleased(Action action) const;   // True for the one frame the key comes up

	void SetKey(Action action, int key);    // Rebind one action, e.g. SetKey(Action::Restart, KEY_T) - for a controls menu later
	int  GetKey(Action action) const;       // Get the key currently bound to an action, e.g. GetKey(Action::Restart) returns KEY_R
    
	// From core_input_actions: SetActionsDefault, with this game's default keys
    void SetDefaults();

private:
    // From core_input_actions: table of which key each action uses (actionInputs)
    std::array<int, (size_t)Action::Count> m_keys = {};
};