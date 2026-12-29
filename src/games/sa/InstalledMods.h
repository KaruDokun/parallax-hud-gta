// The player's mods in the folder of Mod Loader: what there is, what is on, and turning them on and off.
//
// Mod Loader has no interface for other mods, so this one does what a player with a text editor does: it changes the
// settings file (see core/ModLoaderSettings.h), and Mod Loader notices that. ParallaxHUD works without Mod Loader too;
// then there is nothing here.

#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>

namespace parallax::sa::installed_mods
{
    // Mod Loader runs in this game.
    bool HasModLoader();

    // What is in the folder of a mod.
    struct Contents
    {
        int files = 0;
        // Plugins and scripts, which the game keeps until it ends.
        bool staysLoaded = false;
    };

    struct Mod
    {
        std::string name;   // for the screen, in UTF-8
        std::string folder; // for the settings file, in the Windows ANSI code page; empty if that has not all its letters
        std::optional<Contents> contents; // nothing until LookInside() has been there
        bool isItself = false;            // ParallaxHUD
    };

    // Looks for the mods and reads the settings. Everything below is about what this has found.
    void Read();

    std::span<const Mod> Mods();

    bool IsOn(const Mod& mod);
    // How many of them are on.
    int CountOn();

    int Priority(const Mod& mod);

    // Why a mod can't be turned on or off here.
    enum class Lock
    {
        None,
        Itself,    // it would take this menu away
        AllAreOff, // Mod Loader is told to ignore every mod
        Name,      // the settings file can't hold the name of its folder
        Rule,      // a rule for more than this mod covers it, such as "HD*", or another profile does
    };
    Lock LockOf(const Mod& mod);

    // These change the settings in memory; Save() writes them.
    void Turn(const Mod& mod, bool on);
    void SetPriority(const Mod& mod, int priority);

    // Writes the settings file if something has changed. Mod Loader then loads and unloads mods, which can stop the
    // game for a moment, so call it once at the end.
    void Save();

    // Whether Mod Loader does that at once. If not, the changes wait for the next start of the game.
    bool AppliesAtOnce();

    // Finds out what is in the folders of the mods, a little with every call: some have thousands of files. Call every
    // frame. The mod with this number comes first.
    void LookInside(std::size_t first);
}
