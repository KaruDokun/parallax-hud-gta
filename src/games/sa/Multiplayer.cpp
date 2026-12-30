#include "games/sa/Multiplayer.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "core/Log.h"

namespace parallax::sa::multiplayer
{
    bool IsActive()
    {
        // The launcher puts the client into the game before the game runs. Until it is found, every call looks again, in
        // case another launcher does that later.
        static bool active = false;
        if (!active && GetModuleHandleW(L"samp.dll"))
        {
            active = true;
            log::Info("SA-MP is in the game: the pause menu has only Map, Settings and Quit Game");
        }
        return active;
    }
}
