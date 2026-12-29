// The start screen: logo and action prompts, in the style of the Red Dead Redemption 2 main menu.
//
// Story leads to Continue, Load Game and New Game. Load Game is the mod's own screen (LoadScreen.h)
// and Z opens the settings screen (SettingsScreen.h).
//
// Behind it is one of two things, which the player chooses in the settings:
//
//   - the panorama: a game runs, and the screen lies over its world. The world goes on behind the other two screens.
//   - a plain background. No game runs then and no world is loaded: the game waits in its own start menu, and the hooks of
//     the pause menu let this screen draw and read the keys in its place (see PauseMenu.cpp).

#pragma once

namespace parallax::sa::start_screen
{
    // Registers drawing and input. Call once, after the game version check and fonts::Install().
    void Install();

    // True while the player is on the start screen, or on a screen that was opened from it.
    bool IsActive();

    // The same, for the one without the panorama.
    bool IsSimple();

    // The simple start screen with the screens opened from it, and its input. Over the panorama both happen by themselves.
    void Draw();
    void HandleInput();
}
