#include "core/Watch.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <atomic>

#include "core/Crash.h"
#include "core/Log.h"

namespace parallax::watch
{
    namespace
    {
        constexpr DWORD kLookEveryMs = 1000;
        // Before the first frame there are the films of the start, and all mods get ready.
        constexpr DWORD kLongStartMs = 60'000;
        constexpr DWORD kLongFrameMs = 20'000;
        // Two looks tell more than one: if both are in the same place, the game hangs.
        constexpr DWORD kSecondLook = 3; // times as long
        constexpr int kMostLooks = 8;

        constinit std::atomic<const char*> gPhase = "starting";
        constinit std::atomic<DWORD> gLastBeat = 0;
        constinit std::atomic<bool> gHasBegun = false;
        constinit std::atomic<bool> gIsOver = false;
        constinit std::atomic<bool> gIsStill = false; // the log says that no frame comes
        constinit HANDLE gGame = nullptr;

        // Behind another window the game waits on purpose.
        bool IsInFront()
        {
            DWORD process = 0;
            GetWindowThreadProcessId(GetForegroundWindow(), &process);
            return process == GetCurrentProcessId();
        }

        DWORD WINAPI Watch(void*)
        {
            int looks = 0;
            int looksNow = 0;
            DWORD inFrontSince = GetTickCount();
            while (!gIsOver && looks < kMostLooks)
            {
                Sleep(kLookEveryMs);
                const DWORD last = gLastBeat; // before the time, or a frame in between would look like a very long wait
                const DWORD now = GetTickCount();
                if (!IsInFront() || IsDebuggerPresent())
                {
                    inFrontSince = now;
                    continue;
                }
                const DWORD waited = now - last;
                const DWORD longest = gHasBegun ? kLongFrameMs : kLongStartMs;
                if (waited < longest || now - inFrontSince < longest)
                {
                    looksNow = waited < longest ? 0 : looksNow;
                    continue;
                }
                if (looksNow == 0 || (looksNow == 1 && waited >= longest * kSecondLook))
                {
                    ++looks;
                    ++looksNow;
                    gIsStill = true;
                    log::WriteSafely(log::Level::Warning,
                                     "No frame for %lu seconds: the game loads something large, or it hangs. It was %s",
                                     waited / 1000, CurrentPhase());
                    crash::WriteThread(log::Level::Warning, gGame);
                }
            }
            return 0;
        }
    }

    void Start()
    {
        gLastBeat = GetTickCount();
        if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &gGame, 0, FALSE,
                             DUPLICATE_SAME_ACCESS))
        {
            return;
        }
        constexpr DWORD kStack = 64 * 1024;
        if (const HANDLE thread =
                CreateThread(nullptr, kStack, &Watch, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr))
        {
            CloseHandle(thread);
        }
    }

    void Beat()
    {
        const DWORD now = GetTickCount();
        const DWORD waited = now - gLastBeat.exchange(now);
        gHasBegun = true;
        if (gIsStill.exchange(false))
        {
            log::WriteSafely(log::Level::Info, "The game goes on after %lu seconds", waited / 1000);
        }
    }

    void Stop()
    {
        gIsOver = true;
        SetPhase("closing");
    }

    const char* CurrentPhase()
    {
        return gPhase;
    }

    Phase::Phase(const char* name)
        : before_(SetPhase(name))
    {
    }

    Phase::~Phase()
    {
        SetPhase(before_);
    }

    const char* SetPhase(const char* name)
    {
        return gPhase.exchange(name);
    }
}
