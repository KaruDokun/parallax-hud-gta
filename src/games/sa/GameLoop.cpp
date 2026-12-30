#include "games/sa/GameLoop.h"

#include <plugin.h>
#include <safetyhook.hpp>

#include <cstdint>
#include <vector>

#include "core/Log.h"

namespace parallax::sa::game_loop
{
    namespace
    {
        constexpr std::uintptr_t kProcess = 0x53BEE0; // CGame::Process

        // Function-local statics, constructed on first use (see Log.cpp for why).
        std::vector<Handler>& HandlersBefore()
        {
            static std::vector<Handler> handlers;
            return handlers;
        }

        std::vector<Handler>& HandlersAfter()
        {
            static std::vector<Handler> handlers;
            return handlers;
        }

        SafetyHookInline& ProcessHook()
        {
            static SafetyHookInline hook;
            return hook;
        }

        void RunAll(const std::vector<Handler>& handlers)
        {
            for (const Handler handler : handlers)
            {
                handler();
            }
        }

        void __cdecl Process()
        {
            RunAll(HandlersBefore());
            ProcessHook().ccall<void>();
            RunAll(HandlersAfter());
        }
    }

    void Install()
    {
        ProcessHook() = safetyhook::create_inline(reinterpret_cast<void*>(kProcess), reinterpret_cast<void*>(&Process));
        if (!ProcessHook())
        {
            log::Warning("Couldn't hook CGame::Process: with SA-MP the menus won't get any keys");
            plugin::Events::gameProcessEvent.before += [] { RunAll(HandlersBefore()); };
            plugin::Events::gameProcessEvent += [] { RunAll(HandlersAfter()); };
        }
    }

    void BeforeFrame(Handler handler)
    {
        HandlersBefore().push_back(handler);
    }

    void AfterFrame(Handler handler)
    {
        HandlersAfter().push_back(handler);
    }
}
