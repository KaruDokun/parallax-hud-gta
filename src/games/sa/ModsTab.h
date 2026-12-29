// The Mods tab of the settings screen, in place of the menu that Mod Loader adds to the game's own one: a list of the
// player's mods on the left, where each can be turned on and off, and on the right what there is to know about the
// selected one.
//
// The settings screen draws the header and the tabs around it, and passes the keys on (see SettingsScreen.cpp).

#pragma once

#include <span>

#include "core/render/Painter.h"
#include "games/sa/Widgets.h"

namespace parallax::sa::mods_tab
{
    // Without Mod Loader there is no such tab.
    bool IsAvailable();

    // Call when the tab opens: looks for the mods.
    void Open();

    // Call when the tab or the whole screen closes: Mod Loader gets the changes.
    void Close();

    // Reads the keys for this frame. Returns false if the settings screen should handle them: Back or the next tab.
    bool HandleInput();

    void Draw(render::Painter& painter, float opacity);

    std::span<const widgets::Prompt> Prompts();
}
