// Runs a piece of the mod's work so that an error in it doesn't end the game.
//
// The game is a program of 32 bits, and with many mods its memory can be full. Anything that asks for more then throws an
// exception. The code of the game knows none, so one that left the mod would crash it. Everything that the game calls goes
// through here instead: the work stops, the log says what has happened, and the game goes on.
//
// The name of the work also stands in the report of a crash (see Crash.h).

#pragma once

#include <exception>
#include <new>

namespace parallax
{
    // The work that the mod does at this moment in the thread that asks, or null.
    const char* CurrentWork();

    namespace guard
    {
        // Sets the name while it lives.
        class Name
        {
        public:
            explicit Name(const char* name);
            ~Name();
            Name(const Name&) = delete;
            Name& operator=(const Name&) = delete;

        private:
            const char* before_;
        };

        // Writes it into the log; the same work only a few times, because it may fail in every frame.
        void Report(const char* name, const char* reason);
    }

    // Returns false if the work has stopped with an error. `name` has to be a literal: "drawing the map".
    template <class Work>
    bool Guarded(const char* name, Work&& work)
    {
        const guard::Name now(name);
        try
        {
            work();
            return true;
        }
        catch (const std::bad_alloc&)
        {
            guard::Report(name, "the memory of the game is full");
        }
        catch (const std::exception& error)
        {
            guard::Report(name, error.what());
        }
        catch (...)
        {
            guard::Report(name, "an unknown error");
        }
        return false;
    }
}
