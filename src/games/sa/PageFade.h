// Lets the pages of the menus melt into each other (see core/render/CrossFade.h). Only one menu is open at a time, so they
// share it.

#pragma once

namespace parallax::sa::page_fade
{
    // Registers the event handlers. Call once, after the game version check.
    void Install();

    // Call in every frame of the menu, when all of it is drawn except the mouse. `page` is any number that tells what fills
    // the screen; as soon as it changes, the last frame of the page before fades out over the new one.
    void Finish(int page);

    // Call when the menu opens and when it closes: its first page has nothing to fade from.
    void Release();
}
