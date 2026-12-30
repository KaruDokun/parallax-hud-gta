// The functions of the game that the mod replaces or adds something to.
//
// Other mods change functions too, sometimes the same ones. Then the log should say so, because two mods in one place are a
// common reason for trouble.

#pragma once

#include <cstdint>

#include <safetyhook.hpp>

namespace parallax::sa::hooks
{
    // Puts `replacement` in front of the function at `address`. `name` is a literal and only for the log. Returns false if
    // that isn't possible; the caller says what will be missing then.
    bool Create(SafetyHookInline& hook, std::uintptr_t address, void* replacement, const char* name);

    // Looks whether another mod has put its own code in the place of the mod's since then.
    void Check();
}
