// The zones that an SA-MP server puts on the map, such as the territories of its gangs.
//
// SA-MP keeps them to itself, and every version in another place. But in every frame it asks the game to lay each of
// them over the radar, and what it asks for is remembered here.

#pragma once

#include <span>

#include "core/render/Color.h"
#include "games/sa/map/Districts.h"

namespace parallax::sa::server_zones
{
    struct Zone
    {
        Area area;
        render::Color color;
    };

    // Registers the event handlers. Call once, after the game version check.
    void Install();

    // The zones of the last frame before the menu opened. Empty without SA-MP.
    std::span<const Zone> Read();
}
