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

        std::vector<Handler>& HandlersBeforeExit()
        {
            static std::vector<Handler> handlers;
            return handlers;
        }

        // The only call of CGame::Shutdown, right after the last frame. SA-MP puts its own code into that function, which
        // leaves the server and ends the program. Then Windows only lets every library destroy what it still has, and
        // freeing textures at that point can crash.
        auto& ShutdownEvent()
        {
            static plugin::CdeclEvent<plugin::AddressList<0x748E6B, plugin::H_CALL>, plugin::PRIORITY_BEFORE,
                                      plugin::ArgPickNone, void()>
                event;
            return event;
        }

        void Exit()
        {
            static bool done = false;
            if (!done)
            {
                done = true;
                RunAll(HandlersBeforeExit());
                log::Info("The game closes, and the mod has freed its video memory");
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
        ShutdownEvent() += [] { Exit(); };
        plugin::Events::shutdownRwEvent += [] { Exit(); }; // if another mod has changed that call
    }

    void BeforeFrame(Handler handler)
    {
        HandlersBefore().push_back(handler);
    }

    void AfterFrame(Handler handler)
    {
        HandlersAfter().push_back(handler);
    }

    void BeforeExit(Handler handler)
    {
        HandlersBeforeExit().push_back(handler);
    }
}
