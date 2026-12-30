// The buttons of a gamepad as small pictures, for prompts and lists: white with a dark ring, like the key caps. Drawn
// here from simple shapes, without the logos and the colors of any maker.

#pragma once

#include "core/Gamepad.h"
#include "core/render/Painter.h"
#include "games/sa/MenuKeys.h"

namespace parallax::sa::button_picture
{
    // The width of a button that is drawn this high.
    float Width(const render::Painter& painter, gamepad::Button button, menu_keys::Style style, float height);

    // Draws a button from this corner on.
    void Draw(render::Painter& painter, render::Vec2 topLeft, gamepad::Button button, menu_keys::Style style, float height,
              float opacity);
}
