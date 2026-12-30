// The names of the weapons. The game itself has none: it only shows their pictures.

#pragma once

#include "games/sa/Localization.h"

namespace parallax::sa::weapon_names
{
    // `type` is an eWeaponType. An empty text for a number without a weapon.
    const localization::Text& Of(int type);
}
