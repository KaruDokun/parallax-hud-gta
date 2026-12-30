// What the log says about the game around the mod: the computer, the other mods, and what happens while the player plays.
//
// Most of the reports are about a game that the author of the mod can't see. So the log has to answer the usual questions
// by itself: which mods were there, what the player did, and how much memory was left. The report of a crash (see
// core/Crash.h) gets the state of the game in the last frame from here.

#pragma once

namespace parallax::sa::diagnostics
{
    // Writes what is known at the very beginning. Works with every version of the game.
    void WriteBeginning();

    // Call once, after the game version check and before anything else is installed.
    void Install();
}
