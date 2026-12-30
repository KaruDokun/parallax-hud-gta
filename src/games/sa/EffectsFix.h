// Repairs a fault of the game that crashes it at 0x4AA3A1 while a save is loaded from a running game.
//
// A restart deletes all effects, but the game keeps a list of those that belong to objects, such as smoke over a
// chimney, and the list still points to them. An object that can be seen from more than 300 meters keeps its model
// longer than the others. When its model goes, the game stops an effect that is already deleted.
//
// The objects of the original game don't seem to run into this, but mods for effects add waves that are seen from two
// kilometers. The panorama behind the start menu makes every load a load from a running game.

#pragma once

namespace parallax::sa::effects_fix
{
    // Call once, after the game version check.
    void Install();
}
