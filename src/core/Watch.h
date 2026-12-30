// Watches whether the game still moves, and knows what it does at the moment.
//
// A game that stands still leaves nothing behind: no error, only a player who ends it. So a small thread looks from time to
// time, and when no frame has come for long, the log says where the game is. That can also be a long loading.

#pragma once

namespace parallax::watch
{
    // Call once, in the thread of the game.
    void Start();

    // The game has begun a new frame, of the world or of a menu.
    void Beat();

    // The game closes: no more frames.
    void Stop();

    // What the game does at the moment, for the reports: "loading the world".
    const char* CurrentPhase();

    // Sets it while it lives. `name` has to be a literal.
    class Phase
    {
    public:
        explicit Phase(const char* name);
        ~Phase();
        Phase(const Phase&) = delete;
        Phase& operator=(const Phase&) = delete;

    private:
        const char* before_;
    };

    // The same for something that begins and ends in two places. Returns the one before.
    const char* SetPhase(const char* name);
}
