// Saves small files so that a crash can't damage them.

#pragma once

#include <filesystem>
#include <string_view>

namespace parallax
{
    // Replaces the whole file. The text goes into a new file beside it first, which then takes its name, so there is always
    // either the old file or the new one. Returns false if nothing could be saved.
    bool SaveFile(const std::filesystem::path& path, std::string_view text);
}
