// Which button of the gamepad does what in the game: for the Controls tab and for the keys in the game's help texts.

#pragma once

#include "core/Gamepad.h"

namespace parallax::sa::gamepad_actions
{
    // The button of an action (e_ControllerAction), or the stick. None if a gamepad has nothing for it.
    gamepad::Button ButtonOf(int action);
}
