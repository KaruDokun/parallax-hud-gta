#include "games/sa/map/Territories.h"

#include <plugin.h>
#include <CGangWars.h>
#include <CZoneInfo.h>

#include <algorithm>
#include <cstdint>
#include <span>

#include "core/Log.h"
#include "games/sa/Multiplayer.h"
#include "games/sa/map/GameZones.h"
#include "games/sa/map/ServerZones.h"

namespace parallax::sa
{
    namespace
    {
        constexpr int kGangCount = 3; // those that have territories; the other gangs come after them

        // What the game knows about a zone besides its place. plugin-sdk has the structure but not the array.
        CZoneInfo& InfoOf(const GameZone& zone)
        {
            constexpr std::uintptr_t kZoneInfos = 0xBA1DF0;
            return reinterpret_cast<CZoneInfo*>(kZoneInfos)[zone.info];
        }

        enum class RadarMode
        {
            Hidden,
            Shown,
            Flashing, // it is under attack
        };

        RadarMode ModeOf(const CZoneInfo& info)
        {
            return static_cast<RadarMode>(static_cast<std::uint8_t>(info.m_nFlags) >> 5 & 3);
        }

        // The colors are made for the dark radar. On this map they are softer.
        render::Color Soften(render::Color color)
        {
            return render::Mix(color, render::colors::kWhite.WithAlpha(color.a), 0.28f).Faded(0.6f);
        }

        std::vector<Territory> ReadServerZones()
        {
            std::vector<Territory> territories;
            for (const server_zones::Zone& zone : server_zones::Read())
            {
                Territory& territory = territories.emplace_back();
                territory.area = zone.area;
                territory.color = Soften(zone.color);
                territory.frame = render::Mix(zone.color.WithAlpha(224), render::colors::kWhite.WithAlpha(224), 0.15f);
            }
            return territories;
        }
    }

    std::vector<Territory> ReadTerritories()
    {
        if (multiplayer::IsActive())
        {
            std::vector<Territory> zones = ReadServerZones();
            log::Info("Map: {} zones of the server", zones.size());
            return zones;
        }
        std::vector<Territory> territories;
        if (!CGangWars::bGangWarsActive)
        {
            return territories;
        }
        for (const GameZone& zone : GameZones())
        {
            if (zone.info <= 0) // the first one stands for all of the map
            {
                continue;
            }
            CZoneInfo& info = InfoOf(zone);
            if (ModeOf(info) == RadarMode::Hidden || !CGangWars::CanPlayerStartAGangWarHere(&info))
            {
                continue;
            }
            const std::span<const char> strength(info.m_nGangDensity, kGangCount);
            const CRGBA& stored = info.m_ZoneColor;
            territories.push_back({{static_cast<float>(zone.x1), static_cast<float>(zone.y1), static_cast<float>(zone.x2),
                                    static_cast<float>(zone.y2)},
                                   Soften({stored.r, stored.g, stored.b, stored.a}),
                                   static_cast<int>(std::ranges::max_element(strength) - strength.begin()),
                                   ModeOf(info) == RadarMode::Flashing});
        }
        return territories;
    }
}
