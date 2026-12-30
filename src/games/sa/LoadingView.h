// What lies over the picture of the loading screen: the texts, a ring that turns, and the line that says how far the
// loading is. When and why it is shown is in Loading.cpp.

#pragma once

#include <string_view>

#include "core/render/Painter.h"

namespace parallax::sa::loading_view
{
    struct View
    {
        std::string_view place; // small, above the title
        std::string_view title;
        std::string_view text;
        float share = 0.0f;   // how far it is, from 0 to 1
        float seconds = 0.0f; // since the screen has come up; the ring turns with it
        float opacity = 1.0f;
    };

    // Also makes the picture darker where the texts are.
    void Draw(render::Painter& painter, const View& view);

    // Only the line at the bottom of the screen, for the title picture at the start of the game.
    void DrawLine(render::Painter& painter, float share, float opacity);
}
