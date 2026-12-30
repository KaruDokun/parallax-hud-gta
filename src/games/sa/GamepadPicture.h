// A picture of the gamepad with what its buttons do written around it, for the Controls tab.

#pragma once

#include "core/Gamepad.h"
#include "core/render/Painter.h"
#include "games/sa/KeyBindings.h"

namespace parallax::sa::gamepad_picture
{
    // Loads the pictures of the two gamepads. Call once, after the game version check.
    void Install();

    // Draws the gamepad in the middle of `area`, and the buttons that do something in this situation on both sides.
    // `scale` is how much smaller than designed everything is.
    void Draw(render::Painter& painter, const render::Rect& area, const key_bindings::Situation& situation, float scale,
              float opacity);
}
