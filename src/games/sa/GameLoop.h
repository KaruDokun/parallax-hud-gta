// The frames of the game. CGame::Process runs once in each of them, also while the menu is open: it reads the keys, runs
// the menu and moves the world on.
//
// The event of plugin-sdk for this changes the one call of that function. SA-MP writes its own call over it, and the mod
// then never hears of a frame again. So the function itself is hooked here, and it doesn't matter who calls it.
//
// The end of the game is here too, for a similar reason: under SA-MP the game never comes to the point where it shuts
// RenderWare down.

#pragma once

namespace parallax::sa::game_loop
{
    using Handler = void (*)();

    // Call once, after the game version check. Handlers can be added before and after it.
    void Install();

    // Every handler has a name for the log, a literal that says what it does: "reading the keys". An error in one stops only
    // this one (see core/Guard.h).

    // Runs before the game reads its keys.
    void BeforeFrame(const char* name, Handler handler);
    // Runs when the world has moved on, and before it is drawn.
    void AfterFrame(const char* name, Handler handler);

    // Runs once when the game closes, while RenderWare and Direct3D are still there. Everything on the video card has to
    // be freed now.
    void BeforeExit(const char* name, Handler handler);

    // True from then on.
    bool HasClosed();
}
