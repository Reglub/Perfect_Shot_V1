#include "core/input.h"

Input::Input()
{
    SetDefaults();
}

// From raylib's core_input_actions: SetActionsDefault, with this game's default keys
void Input::SetDefaults()
{
    SetKey(Action::Restart, KEY_R);
}

// set the key matched to the action
void Input::SetKey(Action action, int key)
{
    if (action < Action::Count) m_keys[(size_t)action] = key;
}

// get the key matched to the action
int Input::GetKey(Action action) const
{
    return (action < Action::Count) ? m_keys[(size_t)action] : KEY_NULL;
}

// 3 key states: pressed, down, released. from raylib's core_input_actions example.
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