#include "games/sa/map/ServerZones.h"

#include <plugin.h>
#include <safetyhook.hpp>
#include <CMenuManager.h>
#include <CRGBA.h>
#include <CRect.h>

#include <intrin.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "core/Guard.h"
#include "core/Log.h"
#include "games/sa/GameLoop.h"
#include "games/sa/Hooks.h"
#include "games/sa/Multiplayer.h"

namespace parallax::sa::server_zones
{
    namespace
    {
        // CRadar::DrawAreaOnRadar(const CRect& area, const CRGBA& color, bool inMenu)
        constexpr std::uintptr_t kDrawArea = 0x5853D0;
        // The code of the game. It uses this function too: for the gangs of the story, and for the horizon in a plane.
        constexpr std::uintptr_t kGameBegin = 0x401000;
        constexpr std::uintptr_t kGameEnd = 0x857000;

        // Function-local statics, constructed on first use (see Log.cpp for why).
        std::vector<Zone>& Zones()
        {
            static std::vector<Zone> zones;
            return zones;
        }

        SafetyHookInline& DrawAreaHook()
        {
            static SafetyHookInline hook;
            return hook;
        }

        void Remember(const CRect& area, const CRGBA& color)
        {
            // Some servers darken all of the state with one zone.
            constexpr float kWholeMap = 5500.0f;
            const auto [left, right] = std::minmax(area.left, area.right);
            const auto [bottom, top] = std::minmax(area.top, area.bottom);
            const bool isWholeMap = right - left > kWholeMap && top - bottom > kWholeMap;
            if (right > left && top > bottom && color.a > 0 && !isWholeMap)
            {
                Zones().push_back({{left, bottom, right, top}, {color.r, color.g, color.b, color.a}});
            }
        }

        void __cdecl DrawArea(const CRect& area, const CRGBA& color, bool inMenu)
        {
            const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
            const bool isGame = caller >= kGameBegin && caller < kGameEnd;
            if (!inMenu && !isGame)
            {
                Guarded("remembering a zone of the server", [&] { Remember(area, color); });
            }
            DrawAreaHook().ccall<void>(&area, &color, inMenu);
        }

        // Runs before the radar is drawn. While the menu is open there is no radar, and the last zones stay.
        void BeginFrame()
        {
            if (!multiplayer::IsActive() || FrontEndMenuManager.m_bMenuActive)
            {
                return;
            }
            Zones().clear();

            static bool isInstalled = false;
            if (!isInstalled)
            {
                isInstalled = true;
                if (!hooks::Create(DrawAreaHook(), kDrawArea, reinterpret_cast<void*>(&DrawArea),
                                   "CRadar::DrawAreaOnRadar"))
                {
                    log::Warning("Couldn't hook CRadar::DrawAreaOnRadar: the map won't show the zones of the server");
                }
            }
        }
    }

    void Install()
    {
        game_loop::AfterFrame("beginning with the zones of the server", &BeginFrame);
    }

    std::span<const Zone> Read()
    {
        return Zones();
    }
}
