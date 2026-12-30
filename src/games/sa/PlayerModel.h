// The player's character for the CJ tab: a second one, in the same body and clothes, that only stands and breathes.
//
// It is made the way the game makes its own pedestrians, so it also shows the characters that other mods bring. It
// isn't a part of the world: nobody meets it, and it goes away with the tab.

#pragma once

#include "core/render/Canvas.h"
#include "core/render/Geometry.h"

namespace parallax::sa::player_model
{
    // Returns false, and writes the reason to the log, if there is nothing to show. The page has to work without it.
    bool Create();

    // Does nothing without a model.
    void Destroy();

    bool Exists();

    // Turns it by an angle in radians, to the right of the screen.
    void Turn(float angle);

    // Draws it standing in this part of the canvas, from the head to the feet. Call inside the game's 2D pass, while no
    // Painter exists: both change the same states. `seconds` is the time since the last frame.
    void Draw(const render::Canvas& canvas, const render::Rect& area, float seconds);
}
