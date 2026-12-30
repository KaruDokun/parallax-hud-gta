// The libraries and mods that are loaded into the game, for the log. Players rarely know all of them, and the names in the
// report of a crash mean more with a version and a date.

#pragma once

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

namespace parallax
{
    struct LoadedFile
    {
        std::string name;    // in UTF-8, from the folder of the game on; only the name for a file from elsewhere
        std::string version; // as its properties in Windows show it, or empty
        std::string made;    // the day when it was built: "2024-03-01", or empty
        std::uintptr_t address = 0;
        std::uint32_t size = 0; // in memory
        bool isInGame = false;  // in the folder of the game or below
    };

    // Without the game's program and the files of Windows itself, the ones of the game's folder first. `known` has the
    // addresses of the files that it leaves out, and gets the new ones.
    std::vector<LoadedFile> FindLoadedFiles(std::unordered_set<std::uintptr_t>& known);

    // When the file was built that this address is in: "2026-12-30 21:14 UTC", or empty.
    std::string BuildTimeOf(const void* address);
}
