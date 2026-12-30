// The flat map that the game shows on its radar, in the colors of the 3D map.
//
// Making the 3D map takes a minute or more, and this one only a moment. So the map screen has something to show at once.

#pragma once

#include <filesystem>

#include "core/map/FlatPicture.h"

namespace parallax::sa::baker
{
    // Throws files::FileError if the game's files can't be used, or std::bad_alloc.
    map::FlatPicture ReadFlatMap(const std::filesystem::path& game);
}
