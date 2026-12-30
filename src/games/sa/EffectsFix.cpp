#include "games/sa/EffectsFix.h"

#include <plugin.h>
#include <safetyhook.hpp>
#include <Fx_c.h>

#include <cstdint>

#include "core/Log.h"

namespace parallax::sa::effects_fix
{
    namespace
    {
        // Fx_c::Reset deletes all effects. Only CGame::ShutDownForRestart calls it.
        constexpr std::uintptr_t kReset = 0x49EAE0;

        // A function-local static, constructed on first use (see Log.cpp for why).
        SafetyHookInline& ResetHook()
        {
            static SafetyHookInline hook;
            return hook;
        }

        void __fastcall Reset(Fx_c* effects, void*)
        {
            // Deletes the effects of objects and empties the list. The game itself does this only when it quits.
            log::Info("Effects: {} of objects deleted before the restart", effects->m_entityFxList.count);
            effects->ExitEntitySystems();
            ResetHook().thiscall<void>(effects);
        }
    }

    void Install()
    {
        ResetHook() = safetyhook::create_inline(reinterpret_cast<void*>(kReset), reinterpret_cast<void*>(&Reset));
        if (!ResetHook())
        {
            log::Warning("Couldn't hook Fx_c::Reset: with mods for effects, loading a save can crash the game");
        }
    }
}
