// The pause menu, in the style of GTA 6's: a panel on the left over the blurred game, and the tabs CJ, Map, Brief and
// Stats that open from it. Also the Save Game screen at a save point.
//
// The game keeps running its own menu: opening and closing it, pausing the world and sound. The mod draws its pages in
// place of the stock ones and handles the input there. Which page is open is always the game's own state; the tabs, the
// settings and Load Game lie over the main page. Only if the game has no map at all the stock page still opens, and
// leaving it leads back here by itself. See docs/research/menu-manager.md.
//
// What the keys do is in MenuKeys.h. The mouse works too. A gamepad's Start opens and closes the menu.

#pragma once

namespace parallax::sa::pause_menu
{
    // Installs the hooks. Call once, after fonts::Install().
    void Install();

    // The hooks are in place. The simple start menu needs them too, because they draw it and pass it the keys.
    bool ReplacesStockPages();
}
