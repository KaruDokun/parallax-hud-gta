// The settings of Mod Loader (https://github.com/thelink2012/modloader): which of the player's mods are on, and which
// of two mods wins when both replace the same file.
//
// Mod Loader keeps them in modloader.ini, a text file that players also edit by hand, and reads it again soon after it
// has changed. So everything here is text in and text out: nothing of Mod Loader's memory is touched. Only the lines of
// the mod that changes are replaced, and the player's own comments and their order stay.
//
// The settings belong to a profile, and one of the profiles is in use. A profile can take settings over from others.
//
// Names of mods are the names of their folders in the Windows ANSI code page, as Mod Loader reads them. Capitals make no
// difference. Nothing here needs the game, so the tests cover it.

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace parallax::mod_loader
{
    // What Mod Loader gives a mod without a priority of its own.
    inline constexpr int kDefaultPriority = 50;

    // One INI file, read the way Mod Loader reads it: a semicolon starts a comment, spaces around names and values
    // don't count, and of two equal names in a section the first one is used.
    class IniText
    {
    public:
        struct Entry
        {
            std::string name;
            std::string value;
            std::size_t line = 0;
        };

        struct Section
        {
            std::string name;
            std::size_t line = 0; // of its heading
            std::vector<Entry> entries;
        };

        explicit IniText(std::string_view text);

        std::string Text() const;

        // In the order of the file. A name can come more than once.
        const std::vector<Section>& Sections() const
        {
            return sections_;
        }

        // Here capitals count, as they do for Mod Loader. Put() and Remove() take no notice of them.
        std::optional<std::string> Find(std::string_view section, std::string_view name) const;

        // Gives a name in a section this value, or none if it is empty. A name that is there keeps its line and the comment
        // behind it. A new one goes to the end of the section, and a section that is missing to the end of the file.
        void Put(std::string_view section, std::string_view name, std::string_view value);

        // Removes the lines with this name from a section.
        void Remove(std::string_view section, std::string_view name);

    private:
        void Parse();

        std::vector<std::string> lines_;
        std::string lineEnd_;
        std::vector<Section> sections_;
    };

    // Whether Mod Loader notices by itself that modloader.ini has changed. If not, a change waits for the next start of the
    // game. `config` is the text of its other settings file, .data/config.ini.
    bool NoticesChanges(std::string_view config);

    // Whether the settings can hold the name of a mod: a semicolon would start a comment, and an equals sign a value.
    bool CanBeWritten(std::string_view mod);

    class Settings
    {
    public:
        // `main` is the text of modloader.ini. The others are the files in the folder .profiles: more profiles can be
        // there.
        explicit Settings(std::string_view main, const std::vector<std::string>& others = {});

        // Mod Loader is told to ignore every mod.
        bool IgnoresAll() const;

        bool IsOn(std::string_view mod) const;
        int Priority(std::string_view mod) const;
        int HighestPriority() const;

        // Turns a mod on or off. Returns false, and changes nothing, where the line of this mod doesn't decide: when a
        // pattern such as "HD*" or another profile covers it, or when the name can't be written into the file.
        bool TurnOn(std::string_view mod, bool on);

        // From 1 to HighestPriority(). Returns false, and changes nothing, if another profile decides or the name can't be
        // written into the file.
        bool SetPriority(std::string_view mod, int priority);

        // The file with the profile in use, and the only one that ever changes: 0 is modloader.ini, 1 the first of the
        // others.
        std::size_t File() const;
        std::string Text() const;

    private:
        struct Profile
        {
            std::string name;
            std::size_t file = 0;
            std::optional<bool> ignoresAll;
            std::optional<bool> excludesAll;
            std::vector<std::string> parentNames;
            std::vector<std::size_t> parents;
            std::vector<std::pair<std::string, int>> priorities;
            std::vector<std::string> ignored;
            std::vector<std::string> included;
            std::vector<std::string> exclusive;
        };

        void Read();
        void ReadProfile(Profile& profile) const;
        void FindParents();

        const Profile& InUse() const;
        // The name of a section of the profile in use, such as "Profiles.Default.IgnoreMods".
        std::string SectionName(std::string_view kind) const;

        // A profile that doesn't have the flag takes it over from its parents.
        bool Has(const Profile& profile, std::optional<bool> Profile::*flag, int depth = 0) const;
        bool IsListed(std::string_view mod, std::vector<std::string> Profile::*list) const;
        // Another profile has this mod for itself.
        bool IsTaken(std::string_view mod) const;
        bool Inherits(const Profile& profile, const Profile& from, int depth = 0) const;

        // Changes the text and reads it again. If the check fails then, everything goes back.
        template <class Change, class Check>
        bool Try(const Change& change, const Check& check);

        std::vector<IniText> files_;
        std::vector<Profile> profiles_;
        std::size_t inUse_ = 0;
        int highestPriority_ = 100;
    };
}
