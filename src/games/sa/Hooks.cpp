#include "games/sa/Hooks.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

#include "core/Crash.h"
#include "core/Log.h"

namespace parallax::sa::hooks
{
    namespace
    {
        // A jump to another place: one byte for it, and four for the way.
        constexpr unsigned char kJump = 0xE9;
        using Beginning = std::array<unsigned char, 5>;

        struct Entry
        {
            std::uintptr_t address = 0;
            const char* name = nullptr;
            Beginning beginning{}; // with the mod's hook in it
            bool isReported = false;
        };

        // A function-local static, constructed on first use (see Panorama.cpp for why).
        std::vector<Entry>& All()
        {
            static std::vector<Entry> entries;
            return entries;
        }

        Beginning Read(std::uintptr_t address)
        {
            Beginning beginning;
            std::memcpy(beginning.data(), reinterpret_cast<const void*>(address), beginning.size());
            return beginning;
        }

        // The code that a function leads to now, through all jumps. Null if it doesn't begin with one.
        const void* TargetOf(std::uintptr_t address)
        {
            constexpr int kMostJumps = 6;
            constexpr unsigned char kFarJump[] = {0xFF, 0x25}; // and then the address of the target's address
            const std::uintptr_t first = address;
            for (int i = 0; i < kMostJumps; ++i)
            {
                const Beginning beginning = Read(address);
                if (beginning.front() == kJump)
                {
                    std::int32_t way = 0;
                    std::memcpy(&way, beginning.data() + 1, sizeof(way));
                    address += beginning.size() + static_cast<std::uintptr_t>(way);
                }
                else if (std::memcmp(beginning.data(), kFarJump, sizeof(kFarJump)) == 0)
                {
                    std::uintptr_t* place = nullptr;
                    std::memcpy(&place, reinterpret_cast<const void*>(address + sizeof(kFarJump)), sizeof(place));
                    address = *place;
                }
                else
                {
                    break;
                }
            }
            return address != first ? reinterpret_cast<const void*>(address) : nullptr;
        }
    }

    bool Create(SafetyHookInline& hook, std::uintptr_t address, void* replacement, const char* name)
    {
        // Some functions of this game's program begin with a jump of their own, to another part of the program.
        const auto known = std::ranges::find(All(), address, &Entry::address);
        const void* target = TargetOf(address);
        if (known == All().end() && target && !crash::IsInProgram(target))
        {
            log::Info("Hooks: {} at 0x{:X} was changed before, and leads to {}", name, address, crash::PlaceOf(target).text);
        }
        hook = safetyhook::create_inline(reinterpret_cast<void*>(address), replacement);
        if (!hook)
        {
            log::Error("Hooks: {} at 0x{:X} can't be changed", name, address);
            return false;
        }
        if (known != All().end())
        {
            known->beginning = Read(address); // two parts of the mod share this function
        }
        else
        {
            All().push_back({.address = address, .name = name, .beginning = Read(address)});
        }
        return true;
    }

    void Check()
    {
        for (Entry& entry : All())
        {
            const Beginning now = Read(entry.address);
            if (entry.isReported || now == entry.beginning)
            {
                continue;
            }
            entry.isReported = true;
            const void* target = TargetOf(entry.address);
            log::Warning("Hooks: another mod has changed {} at 0x{:X} after ParallaxHUD{}{}", entry.name, entry.address,
                         target ? ", and it leads to " : "", target ? crash::PlaceOf(target).text : "");
        }
    }
}
