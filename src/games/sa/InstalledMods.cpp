#include "games/sa/InstalledMods.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include <utility>
#include <vector>

#include "core/Log.h"
#include "core/ModLoaderSettings.h"
#include "core/Module.h"

namespace parallax::sa::installed_mods
{
    namespace
    {
        namespace fs = std::filesystem;
        using Clock = std::chrono::steady_clock;

        constexpr const wchar_t* kModLoader = L"modloader.asi";
        constexpr const char* kSettingsFile = "modloader.ini";

        // How long LookInside() may take: a small part of a frame.
        constexpr auto kLookingTime = std::chrono::microseconds(1500);

        // Plugins of the game, and the scripts of CLEO with their own extensions for every version.
        constexpr std::array<const wchar_t*, 7> kStaysLoaded{L".asi", L".cleo", L".cm",  L".cs",
                                                             L".cs3", L".cs4",  L".cs5"};

        struct Search
        {
            std::size_t mod = 0;
            fs::recursive_directory_iterator next;
            Contents found;
        };

        struct State
        {
            fs::path folder; // the one with the mods
            std::vector<Mod> mods;
            std::vector<fs::path> paths; // of the same mods
            mod_loader::Settings settings{""};
            std::vector<fs::path> files; // of the settings, in the order that they have for them
            bool noticesChanges = true;
            bool isChanged = false;
            int countOn = 0;
            std::optional<Search> search;
        };

        // A function-local static, constructed on first use (see Log.cpp for why).
        State& Current()
        {
            static State state;
            return state;
        }

        // Newer versions of Mod Loader look beside their own file first.
        fs::path FindFolder()
        {
            std::error_code error;
            const fs::path beside = DirectoryOf(kModLoader) / "modloader";
            return fs::is_directory(beside, error) ? beside : ProgramDirectory() / "modloader";
        }

        std::string ReadText(const fs::path& path)
        {
            std::ifstream file(path, std::ios::binary);
            return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        }

        // Mod Loader reads the names of the folders and its settings in this code page. Empty if a letter is missing in it.
        std::string ToAnsi(const std::wstring& text)
        {
            const int length = static_cast<int>(text.size());
            std::string result(text.size() * 2, '\0'); // no letter takes more
            BOOL isMissingLetters = FALSE;
            const int size = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, text.data(), length, result.data(),
                                                 static_cast<int>(result.size()), nullptr, &isMissingLetters);
            result.resize(isMissingLetters ? 0 : static_cast<std::size_t>(size));
            return result;
        }

        // In the order of Windows Explorer: "Mod 2" comes before "Mod 10".
        bool ComesBefore(const fs::path& a, const fs::path& b)
        {
            const std::wstring left = a.filename().wstring();
            const std::wstring right = b.filename().wstring();
            return CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE | SORT_DIGITSASNUMBERS, left.c_str(), -1,
                                   right.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN;
        }

        std::vector<fs::path> FindMods(const fs::path& folder)
        {
            std::vector<fs::path> paths;
            std::error_code error;
            for (fs::directory_iterator entry(folder, error); !error && entry != fs::directory_iterator{};
                 entry.increment(error))
            {
                std::error_code unreadable;
                // Mod Loader skips names with a dot in front: its own folders have one.
                if (entry->is_directory(unreadable) && !entry->path().filename().wstring().starts_with(L'.'))
                {
                    paths.push_back(entry->path());
                }
            }
            if (error)
            {
                log::Warning("Couldn't look for mods in {}: error {}", log::ToUtf8(folder), error.value());
            }
            std::ranges::sort(paths, ComesBefore);
            return paths;
        }

        // Windows takes no notice of capitals, and Mod Loader starts the plugins by names in small letters.
        bool IsSameName(const fs::path& a, const fs::path& b)
        {
            return _wcsicmp(a.c_str(), b.c_str()) == 0;
        }

        // The name of the folder in `folder` that this mod runs from. Empty if it runs from somewhere else.
        fs::path OwnFolder(const fs::path& folder)
        {
            std::error_code error;
            for (fs::path path = ModuleDirectory(); path.has_relative_path(); path = path.parent_path())
            {
                if (fs::equivalent(path.parent_path(), folder, error))
                {
                    return path.filename();
                }
            }
            return {};
        }

        // The profiles in files of their own. Mod Loader reads them in the order in which Windows lists them.
        std::vector<fs::path> FindProfiles(const fs::path& folder)
        {
            std::vector<fs::path> paths;
            std::error_code error;
            for (fs::directory_iterator entry(folder / ".profiles", error); !error && entry != fs::directory_iterator{};
                 entry.increment(error))
            {
                if (IsSameName(entry->path().extension(), L".ini"))
                {
                    paths.push_back(entry->path());
                }
            }
            return paths;
        }

        void Count()
        {
            State& state = Current();
            state.countOn = static_cast<int>(std::ranges::count_if(state.mods, IsOn));
        }

        // The next mod to look into, or nothing if all are done.
        std::optional<std::size_t> NextToSearch(std::size_t first)
        {
            const std::vector<Mod>& mods = Current().mods;
            if (first < mods.size() && !mods[first].contents)
            {
                return first;
            }
            const auto next = std::ranges::find_if(mods, [](const Mod& mod) { return !mod.contents; });
            return next == mods.end() ? std::nullopt : std::optional(static_cast<std::size_t>(next - mods.begin()));
        }

        void CountFile(const fs::directory_entry& entry, Contents& contents)
        {
            std::error_code error;
            if (!entry.is_regular_file(error))
            {
                return;
            }
            ++contents.files;
            const fs::path extension = entry.path().extension();
            contents.staysLoaded = contents.staysLoaded ||
                                   std::ranges::any_of(kStaysLoaded, [&](const wchar_t* known)
                                                       { return IsSameName(extension, known); });
        }
    }

    bool HasModLoader()
    {
        return GetModuleHandleW(kModLoader) != nullptr;
    }

    void Read()
    {
        State& state = Current();
        state = {};
        state.folder = FindFolder();

        state.files = FindProfiles(state.folder);
        std::vector<std::string> profiles;
        std::ranges::transform(state.files, std::back_inserter(profiles), ReadText);
        state.files.insert(state.files.begin(), state.folder / kSettingsFile);
        state.settings = mod_loader::Settings(ReadText(state.files.front()), profiles);
        state.noticesChanges = mod_loader::NoticesChanges(ReadText(state.folder / ".data" / "config.ini"));

        state.paths = FindMods(state.folder);
        const fs::path own = OwnFolder(state.folder);
        for (const fs::path& path : state.paths)
        {
            const fs::path name = path.filename();
            state.mods.push_back(
                {.name = log::ToUtf8(name), .folder = ToAnsi(name.wstring()), .contents = {}, .isItself = IsSameName(name, own)});
        }
        Count();
        log::Info("Mod Loader: {} of {} mods in {} are on", state.countOn, state.mods.size(), log::ToUtf8(state.folder));
    }

    std::span<const Mod> Mods()
    {
        return Current().mods;
    }

    bool IsOn(const Mod& mod)
    {
        return Current().settings.IsOn(mod.folder);
    }

    int CountOn()
    {
        return Current().countOn;
    }

    int Priority(const Mod& mod)
    {
        return Current().settings.Priority(mod.folder);
    }

    Lock LockOf(const Mod& mod)
    {
        if (mod.isItself)
        {
            return Lock::Itself;
        }
        mod_loader::Settings attempt = Current().settings;
        if (attempt.IgnoresAll())
        {
            return Lock::AllAreOff;
        }
        if (!mod_loader::CanBeWritten(mod.folder))
        {
            return Lock::Name;
        }
        return attempt.TurnOn(mod.folder, !attempt.IsOn(mod.folder)) ? Lock::None : Lock::Rule;
    }

    void Turn(const Mod& mod, bool on)
    {
        State& state = Current();
        if (mod.isItself || state.settings.IsOn(mod.folder) == on || !state.settings.TurnOn(mod.folder, on))
        {
            return;
        }
        state.isChanged = true;
        Count();
        log::Info("Mod Loader: {} is turned {}", mod.name, on ? "on" : "off");
    }

    void SetPriority(const Mod& mod, int priority)
    {
        State& state = Current();
        if (state.settings.Priority(mod.folder) != priority && state.settings.SetPriority(mod.folder, priority))
        {
            state.isChanged = true;
        }
    }

    void Save()
    {
        State& state = Current();
        if (!state.isChanged)
        {
            return;
        }
        state.isChanged = false;

        const fs::path& path = state.files[state.settings.File()];
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file << state.settings.Text();
        file.close();
        if (!file)
        {
            log::Error("Mod Loader: the changes are lost, because {} can't be written", log::ToUtf8(path));
            return;
        }
        // Mod Loader watches only this file. When the profile in use has a file of its own, this one gets a new date.
        std::error_code error;
        fs::last_write_time(state.files.front(), fs::file_time_type::clock::now(), error);
        log::Info("Mod Loader: the settings are saved to {}", log::ToUtf8(path));
    }

    bool AppliesAtOnce()
    {
        return Current().noticesChanges;
    }

    void LookInside(std::size_t first)
    {
        State& state = Current();
        const Clock::time_point end = Clock::now() + kLookingTime;
        do
        {
            std::error_code error;
            if (!state.search)
            {
                const std::optional<std::size_t> next = NextToSearch(first);
                if (!next)
                {
                    return;
                }
                state.search.emplace();
                state.search->mod = *next;
                state.search->next = fs::recursive_directory_iterator(
                    state.paths[*next], fs::directory_options::skip_permission_denied, error);
            }
            Search& search = *state.search;
            if (error || search.next == fs::recursive_directory_iterator{})
            {
                state.mods[search.mod].contents = search.found;
                state.search.reset();
                continue;
            }
            CountFile(*search.next, search.found);
            search.next.increment(error); // is at the end after an error
        } while (Clock::now() < end);
    }
}
