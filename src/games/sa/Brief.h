// Remembers what the game has told the player: the lines that people speak, the objectives of missions and the help
// texts. For the Brief tab.
//
// The game keeps such a list too, but only of the last 20 texts, and it forgets them whenever it loads the texts of
// another mission.

#pragma once

#include <deque>
#include <string>

namespace parallax::sa::brief
{
    enum class Kind
    {
        Dialogue,
        Help,
        Objective,
    };

    struct Message
    {
        Kind kind = Kind::Objective;
        std::string text; // with the game's marks and in its letters: see GameText.h
    };

    // Starts to listen. Call once, after the game version check.
    void Install();

    // The oldest one first. Empty again after a load and in a new game.
    const std::deque<Message>& Messages();
}
