#include "core/input.h"

Input::Input()
{
    SetDefaults();
}

// From core_input_actions: SetActionsDefault, with this game's default keys
void Input::SetDefaults()
{
    SetKey(Action::Restart, KEY_R);
    SetKey(Action::Shoot, KEY_SPACE);
    SetKey(Action::AimLeft, KEY_LEFT);
    SetKey(Action::AimRight, KEY_RIGHT);
    SetKey(Action::PowerUp, KEY_UP);
    SetKey(Action::PowerDown, KEY_DOWN);
    SetKey(Action::Confirm, KEY_ENTER);
}

void Input::SetKey(Action action, int key)
{
    if (action < Action::Count) m_keys[(size_t)action] = key;
}

int Input::GetKey(Action action) const
{
    return (action < Action::Count) ? m_keys[(size_t)action] : KEY_NULL;
}

// From core_input_actions: check the key matched to the action
// (the example also checks a gamepad button here; skipped for now)
bool Input::IsPressed(Action action) const
{
    return IsKeyPressed(GetKey(action));
}

bool Input::IsDown(Action action) const
{
    return IsKeyDown(GetKey(action));
}

bool Input::IsReleased(Action action) const
{
    return IsKeyReleased(GetKey(action));
}