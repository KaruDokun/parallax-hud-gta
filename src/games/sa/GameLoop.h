// The frames of the game. CGame::Process runs once in each of them, also while the menu is open: it reads the keys, runs
// the menu and moves the world on.
//
// The event of plugin-sdk for this changes the one call of that function. SA-MP writes its own call over it, and the mod
// then never hears of a frame again. So the function itself is hooked here, and it doesn't matter who calls it.

#pragma once

namespace parallax::sa::game_loop
{
    using Handler = void (*)();

    // Call once, after the game version check. Handlers can be added before and after it.
    void Install();

    // Runs before the game reads its keys.
    void BeforeFrame(Handler handler);
    // Runs when the world has moved on, and before it is drawn.
    void AfterFrame(Handler handler);
}
