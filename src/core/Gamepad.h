// The gamepad, for the mod's own screens: which buttons are down, pressed or repeated, and the sticks.
//
// Works like the keyboard in Input.h: the gamepad is read once per frame, and every screen asks the same snapshot. The
// buttons have the names of an Xbox gamepad; A is where Cross is on a PlayStation one, B is Circle, X is Square and Y is
// Triangle.
//
// Gamepads of the Xbox kind are read with XInput, right from Windows. That covers Steam Input and DS4Windows too, which
// show every gamepad as one of this kind. Another gamepad needs somebody who knows it: for San Andreas that is the game
// (see games/sa/MenuKeys.cpp).

#pragma once

#include <array>
#include <cstddef>
#include <optional>

namespace parallax::gamepad
{
    enum class Button
    {
        None,
        A,
        B,
        X,
        Y,
        LB,
        RB,
        LT,
        RT,
        Back, // Select on a PlayStation gamepad
        Start,
        LS, // the left stick, pressed
        RS,
        Up, // the D-pad
        Down,
        Left,
        Right,
        // The left stick pushed far to one side, for moving through lists.
        StickUp,
        StickDown,
        StickLeft,
        StickRight,
        // Only names for prompts: the sticks and the D-pad as a whole.
        LeftStick,
        RightStick,
        DPad,
    };
    inline constexpr std::size_t kButtonCount = static_cast<std::size_t>(Button::DPad) + 1;

    // How a gamepad stands at one moment. The sticks go from -1 to 1, to the right and up; the rest around their
    // middle is taken away already.
    struct Reading
    {
        std::array<bool, kButtonCount> down{};
        float leftX = 0.0f;
        float leftY = 0.0f;
        float rightX = 0.0f;
        float rightY = 0.0f;

        bool& operator[](Button button)
        {
            return down[static_cast<std::size_t>(button)];
        }
    };

    // The first gamepad that Windows knows as one of the Xbox kind. Nothing if there is none.
    std::optional<Reading> ReadXInput();

    // Takes the state of this frame; nothing if no gamepad is connected or the game's window isn't in front. Call once
    // per frame, at its start.
    void Update(const std::optional<Reading>& reading);

    bool IsDown(Button button);

    // True on the frame the button went down.
    bool Pressed(Button button);

    // The same, then again and again while it is held: for lists and sliders.
    bool PressedOrRepeated(Button button);

    // True if any button is down or a stick is pushed.
    bool IsTouched();

    // From -1 to 1: to the right and up.
    float LeftX();
    float LeftY();
    float RightX();
    float RightY();

    // Forgets the presses of this frame. input::Consume() calls it.
    void Consume();
}
