// The territories that the gangs of Los Santos fight for, or on an SA-MP server its own zones.

#pragma once

#include <optional>
#include <vector>

#include "core/render/Color.h"
#include "games/sa/map/Districts.h"

namespace parallax::sa
{
    struct Territory
    {
        Area area;
        render::Color color; // its opacity tells how strong the gang is there
        int gang = 0;        // 0 to 2: Ballas, Grove Street Families, Vagos
        bool attacked = false;
        std::optional<render::Color> frame; // the color of the gang if there is none
    };

    // What the stock map would show now. In the story it is empty before the gang wars begin.
    std::vector<Territory> ReadTerritories();
}
