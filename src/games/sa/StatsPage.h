// The Stats tab: an overview of the progress first, then the game's statistics in its own eight sections. Skills and
// collections have bars.
//
// The bar with the tabs and the keys that change them belong to PauseMenu.cpp.

#pragma once

#include <optional>
#include <span>

#include "core/render/Painter.h"
#include "games/sa/Widgets.h"

namespace parallax::sa::stats_page
{
    // Reads the numbers of the running game. It stands still while the menu is open, so once is enough.
    void Open();

    // Moves the selection and scrolls. `pointed` is what the mouse has moved to, on the canvas. Returns true if the
    // selection has changed.
    bool HandleInput(std::optional<render::Vec2> pointed);

    // The number of the section on the page.
    int OpenSection();

    void Draw(render::Painter& painter);

    std::span<const widgets::Prompt> Prompts();
}
