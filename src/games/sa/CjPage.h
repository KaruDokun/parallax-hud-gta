// The CJ tab, after the pages of the characters in GTA 6: CJ himself as he looks now, his body as bars, and what he has.
//
// The bar with the tabs and the keys that change them belong to PauseMenu.cpp, the model is in PlayerModel.h.

#pragma once

#include <span>

#include "core/render/Painter.h"
#include "games/sa/Widgets.h"

namespace parallax::sa::cj_page
{
    // Makes the model and reads the numbers of the running game. It stands still while the menu is open, so once is enough.
    void Open();

    // Removes the model from the game. Call when the tab or the menu closes; does nothing if it isn't open.
    void Close();

    // Turns the model.
    void HandleInput();

    // Between the background and Draw(), while no Painter exists.
    void DrawModel();

    void Draw(render::Painter& painter, float opacity);

    std::span<const widgets::Prompt> Prompts();
}
