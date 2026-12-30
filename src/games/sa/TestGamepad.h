// A gamepad for those who have none: the keyboard stands in for it, so that the menus can be tried with the buttons and
// prompts of a gamepad. Debug builds only.
//
//   F4  Switches it on and off. While it is on, these keys are buttons and nothing else:
//
//       arrows      D-pad                 Q, E        LB, RB
//       W A S D     left stick            1, 2        LT, RT
//       I J K L     right stick           F, H        left and right stick pressed
//       Enter       A                     P           Start
//       Backspace   B (Esc too)           Tab         Back
//       Del         X
//       R           Y

#pragma once

#include <optional>

#include "core/Gamepad.h"

namespace parallax::sa::test_gamepad
{
    // Call once per frame, after the keyboard has been read. Nothing while it is off.
    std::optional<gamepad::Reading> Read();
}
