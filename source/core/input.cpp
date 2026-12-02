#include "core/input.h"

#include "raymath.h"

namespace
{
    constexpr int   MaxGamepads = 4;          // raylib supports up to 4
    constexpr float StickDeadzone = 0.2f;     // ignore small stick drift (from core_input_gamepad)
    constexpr float StickSpeed = 600.0f;      // a stick pushed all the way moves this many mouse pixels per second

    PlayerInput ReadMouse()
    {
        PlayerInput input;
        input.move = GetMouseDelta();
        input.confirm = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        input.back = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
        return input;
    }

    // From raylib: core_input_gamepad
    PlayerInput ReadGamepad(int gamepad)
    {
        PlayerInput input;
        if (!IsGamepadAvailable(gamepad)) return input;   // not plugged in: does nothing

        Vector2 stick = { GetGamepadAxisMovement(gamepad, GAMEPAD_AXIS_LEFT_X),
                          GetGamepadAxisMovement(gamepad, GAMEPAD_AXIS_LEFT_Y) };
        if (Vector2Length(stick) < StickDeadzone) stick = { 0, 0 };

        // A mouse moves a distance each frame; a stick is held at an angle.
        // Speed x frame time turns "held" into "moved this frame".
        input.move = Vector2Scale(stick, StickSpeed * GetFrameTime());
        input.confirm = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);   // A (Xbox) / Cross (PlayStation)
        input.back = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);     // B (Xbox) / Circle (PlayStation)
        return input;
    }
}

PlayerInput Input::Read(int device)
{
    return (device == Mouse) ? ReadMouse() : ReadGamepad(device);
}

PlayerInput Input::ReadAll()
{
    PlayerInput all = ReadMouse();
    for (int gamepad = 0; gamepad < MaxGamepads; ++gamepad)
    {
        const PlayerInput pad = ReadGamepad(gamepad);
        all.move = Vector2Add(all.move, pad.move);
        all.confirm = all.confirm || pad.confirm;
        all.back = all.back || pad.back;
    }
    return all;
}