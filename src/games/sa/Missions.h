// Names and short summaries of the story missions, for the Load Game screen. The texts are in assets/missions.json and
// assets/translations.

#pragma once

#include <string>
#include <string_view>

namespace parallax::sa::missions
{
    // Loads the texts. Call once, after the game version check.
    void Install();

    // A save holds the name of its last mission in the language that the game had then. This is the name to show for
    // it: the translated one if the mod has it, otherwise the same.
    std::string Name(const std::string& saved);

    // What happens in the mission with that name in a save. Empty for a name that isn't known, such as one in
    // another language than the game has now.
    std::string_view Summary(const std::string& saved);

    struct Mission
    {
        std::string name;
        std::string_view summary;
    };
    // The one that a new game begins with.
    Mission First();
}
