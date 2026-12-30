// The Brief tab: what the game has said lately, as a list to read again. On the left is what to show: everything, or
// only dialogue, help or objectives.
//
// The bar with the tabs and the keys that change them belong to PauseMenu.cpp.

#pragma once

#include <optional>
#include <span>

#include "core/render/Painter.h"
#include "games/sa/Widgets.h"

namespace parallax::sa::brief_page
{
    void Open();

    // Moves the selection and scrolls. `pointed` is what the mouse has moved to, on the canvas. Returns true if the
    // selection has changed.
    bool HandleInput(std::optional<render::Vec2> pointed);

    // The number of the section on the page.
    int OpenSection();

    void Draw(render::Painter& painter);

    std::span<const widgets::Prompt> Prompts();
}
