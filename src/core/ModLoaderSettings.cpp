#include "core/ModLoaderSettings.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <format>

namespace parallax::mod_loader
{
    namespace
    {
        constexpr std::string_view kSpaces = " \t\r\n\v\f";
        constexpr std::string_view kByteOrderMark = "\xEF\xBB\xBF";
        constexpr std::string_view kDefaultProfile = "Default";

        // Parents of parents and so on. Mod Loader refuses circles; here a limit ends them.
        constexpr int kDeepest = 16;

        std::string_view Trim(std::string_view text)
        {
            if (text.starts_with(kByteOrderMark))
            {
                text.remove_prefix(kByteOrderMark.size());
            }
            const std::size_t first = text.find_first_not_of(kSpaces);
            return first == std::string_view::npos ? std::string_view{}
                                                   : text.substr(first, text.find_last_not_of(kSpaces) - first + 1);
        }

        // Only the English letters have capitals for Mod Loader.
        std::string Lower(std::string_view text)
        {
            std::string result(text);
            std::ranges::transform(result, result.begin(),
                                   [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
            return result;
        }

        bool SameName(std::string_view a, std::string_view b)
        {
            return Lower(a) == Lower(b);
        }

        // How Mod Loader compares the names of folders.
        std::string Normalize(std::string_view name)
        {
            std::string result = Lower(name);
            std::ranges::replace(result, '/', '\\');
            while (result.ends_with('\\'))
            {
                result.pop_back();
            }
            return std::string(Trim(result));
        }

        std::vector<std::string_view> Split(std::string_view text, char separator)
        {
            std::vector<std::string_view> parts;
            for (;;)
            {
                const std::size_t end = text.find(separator);
                parts.push_back(text.substr(0, end));
                if (end == std::string_view::npos)
                {
                    return parts;
                }
                text.remove_prefix(end + 1);
            }
        }

        bool ToBool(std::string_view value)
        {
            return value.size() == 1 ? value != "0" : !SameName(value, "false");
        }

        int ToInt(const std::string& value)
        {
            return static_cast<int>(std::strtol(value.c_str(), nullptr, 0));
        }

        // A * stands for any letters and a ? for one of them. As in Mod Loader, what comes after a * has to be at the end
        // of the name letter by letter, so a second * or a ? there matches nothing.
        bool Matches(std::string_view pattern, std::string_view name)
        {
            const std::size_t star = pattern.find('*');
            const std::string_view head = pattern.substr(0, star);
            if (star == std::string_view::npos ? head.size() != name.size() : head.size() > name.size())
            {
                return false;
            }
            for (std::size_t i = 0; i < head.size(); ++i)
            {
                if (head[i] != '?' && head[i] != name[i])
                {
                    return false;
                }
            }
            if (star == std::string_view::npos)
            {
                return true;
            }
            const std::size_t rest = pattern.find_first_not_of('*', star);
            return rest == std::string_view::npos || name.substr(head.size()).ends_with(pattern.substr(rest));
        }
    }

    // --- IniText --------------------------------------------------------------------------------------------

    IniText::IniText(std::string_view text)
    {
        const std::size_t end = text.find('\n');
        lineEnd_ = end != std::string_view::npos && (end == 0 || text[end - 1] != '\r') ? "\n" : "\r\n";
        for (std::string_view line : Split(text, '\n'))
        {
            if (line.ends_with('\r'))
            {
                line.remove_suffix(1);
            }
            lines_.emplace_back(line);
        }
        Parse();
    }

    std::string IniText::Text() const
    {
        std::string text;
        for (std::size_t i = 0; i < lines_.size(); ++i)
        {
            text += i == 0 ? "" : lineEnd_;
            text += lines_[i];
        }
        return text;
    }

    void IniText::Parse()
    {
        sections_.clear();
        for (std::size_t i = 0; i < lines_.size(); ++i)
        {
            const std::string_view line = Trim(std::string_view(lines_[i]).substr(0, lines_[i].find(';')));
            if (line.empty())
            {
                continue;
            }
            if (line.front() == '[' && line.back() == ']' && line.size() >= 2)
            {
                sections_.push_back({std::string(Trim(line.substr(1, line.size() - 2))), i, {}});
            }
            else if (!sections_.empty())
            {
                const std::size_t equals = line.find('=');
                const std::string_view value = equals == std::string_view::npos ? "" : line.substr(equals + 1);
                sections_.back().entries.push_back(
                    {std::string(Trim(line.substr(0, equals))), std::string(Trim(value)), i});
            }
        }
    }

    std::optional<std::string> IniText::Find(std::string_view section, std::string_view name) const
    {
        for (const Section& found : sections_)
        {
            if (found.name != section)
            {
                continue;
            }
            const auto entry = std::ranges::find(found.entries, name, &Entry::name);
            if (entry != found.entries.end())
            {
                return entry->value;
            }
        }
        return std::nullopt;
    }

    void IniText::Put(std::string_view section, std::string_view name, std::string_view value)
    {
        std::string line = value.empty() ? std::string(name) : std::format("{} = {}", name, value);
        if (line.starts_with('[') && line.ends_with(']'))
        {
            line += '='; // or it would be a heading
        }

        const std::string normalized = Normalize(name);
        const Section* place = nullptr;
        for (const Section& found : sections_)
        {
            if (!SameName(found.name, section))
            {
                continue;
            }
            const auto entry = std::ranges::find(found.entries, normalized,
                                                 [](const Entry& candidate) { return Normalize(candidate.name); });
            if (entry != found.entries.end())
            {
                std::string& old = lines_[entry->line];
                const std::size_t comment = old.find(';');
                old = comment == std::string::npos ? line : line + ' ' + old.substr(comment);
                Parse();
                return;
            }
            place = place ? place : &found;
        }

        if (!place)
        {
            // Two lines are the least there is before a heading: the end of the text before it, and an empty one.
            while (!lines_.empty() && Trim(lines_.back()).empty())
            {
                lines_.pop_back();
            }
            if (!lines_.empty())
            {
                lines_.emplace_back();
            }
            lines_.push_back(std::format("[{}]", section));
            lines_.push_back(line);
            lines_.emplace_back();
            Parse();
            return;
        }

        const auto next = std::ranges::find_if(sections_, [place](const Section& s) { return s.line > place->line; });
        std::size_t end = next == sections_.end() ? lines_.size() : next->line;
        while (end > place->line + 1 && Trim(lines_[end - 1]).empty())
        {
            --end;
        }
        lines_.insert(lines_.begin() + static_cast<std::ptrdiff_t>(end), line);
        Parse();
    }

    void IniText::Remove(std::string_view section, std::string_view name)
    {
        const std::string normalized = Normalize(name);
        std::vector<std::size_t> gone;
        for (const Section& found : sections_)
        {
            for (const Entry& entry : found.entries)
            {
                if (SameName(found.name, section) && Normalize(entry.name) == normalized)
                {
                    gone.push_back(entry.line);
                }
            }
        }
        for (auto line = gone.rbegin(); line != gone.rend(); ++line)
        {
            lines_.erase(lines_.begin() + static_cast<std::ptrdiff_t>(*line));
        }
        Parse();
    }

    // --- Settings -------------------------------------------------------------------------------------------

    bool CanBeWritten(std::string_view mod)
    {
        return !mod.empty() && mod.find_first_of(";=") == std::string_view::npos;
    }

    bool NoticesChanges(std::string_view config)
    {
        return ToBool(IniText(config).Find("Config", "AutoRefresh").value_or("true"));
    }

    Settings::Settings(std::string_view main, const std::vector<std::string>& others)
    {
        files_.emplace_back(main);
        for (const std::string& other : others)
        {
            files_.emplace_back(other);
        }
        Read();
    }

    void Settings::Read()
    {
        const std::string limit = files_.front().Find("Folder.Config", "PriorityLimit").value_or("100");
        highestPriority_ = std::max(1, ToInt(limit));

        // A profile consists of the sections with its name in the first file that has one.
        profiles_.clear();
        const auto find = [this](std::string_view name)
        {
            return std::ranges::find_if(profiles_, [name](const Profile& p) { return SameName(p.name, name); });
        };
        for (std::size_t file = 0; file < files_.size(); ++file)
        {
            for (const IniText::Section& section : files_[file].Sections())
            {
                const std::vector<std::string_view> parts = Split(section.name, '.');
                if (parts.size() == 3 && parts[0] == "Profiles" && !parts[1].empty() && parts[1].front() != '$' &&
                    find(parts[1]) == profiles_.end())
                {
                    profiles_.push_back({.name = std::string(parts[1]), .file = file});
                }
            }
        }

        auto inUse = find(files_.front().Find("Folder.Config", "Profile").value_or(std::string(kDefaultProfile)));
        if (inUse == profiles_.end())
        {
            inUse = find(kDefaultProfile);
        }
        if (inUse == profiles_.end())
        {
            inUse = profiles_.insert(inUse, Profile{.name = std::string(kDefaultProfile)});
        }
        inUse_ = static_cast<std::size_t>(inUse - profiles_.begin());

        for (Profile& profile : profiles_)
        {
            ReadProfile(profile);
        }
        FindParents();
    }

    void Settings::ReadProfile(Profile& profile) const
    {
        const auto names = [](const IniText::Section& section, std::vector<std::string>& list)
        {
            for (const IniText::Entry& entry : section.entries)
            {
                list.push_back(Normalize(entry.name));
            }
        };
        const auto once = [](std::optional<bool>& flag, std::string_view value)
        {
            flag = flag.value_or(ToBool(value));
        };

        for (const IniText::Section& section : files_[profile.file].Sections())
        {
            const std::vector<std::string_view> parts = Split(section.name, '.');
            if (parts.size() != 3 || parts[0] != "Profiles" || !SameName(parts[1], profile.name))
            {
                continue;
            }
            const std::string_view kind = parts[2];
            if (kind == "Config")
            {
                for (const IniText::Entry& entry : section.entries)
                {
                    if (SameName(entry.name, "IgnoreAllMods") || SameName(entry.name, "IgnoreAllFiles"))
                    {
                        once(profile.ignoresAll, entry.value);
                    }
                    else if (SameName(entry.name, "ExcludeAllMods"))
                    {
                        once(profile.excludesAll, entry.value);
                    }
                    else if (SameName(entry.name, "Parents"))
                    {
                        for (const std::string_view parent : Split(entry.value, ','))
                        {
                            profile.parentNames.emplace_back(Trim(parent));
                        }
                    }
                }
            }
            else if (kind == "Priority")
            {
                for (const IniText::Entry& entry : section.entries)
                {
                    // Mod Loader forgets a priority that equals the default one: a parent then decides.
                    const int priority = std::clamp(ToInt(entry.value), 0, highestPriority_);
                    if (priority != kDefaultPriority)
                    {
                        profile.priorities.emplace_back(Normalize(entry.name), priority);
                    }
                }
            }
            else if (kind == "IgnoreMods")
            {
                names(section, profile.ignored);
            }
            else if (kind == "IncludeMods")
            {
                names(section, profile.included);
            }
            else if (kind == "ExclusiveMods")
            {
                names(section, profile.exclusive);
            }
        }
    }

    void Settings::FindParents()
    {
        for (std::size_t i = 0; i < profiles_.size(); ++i)
        {
            Profile& profile = profiles_[i];
            for (const std::string& name : profile.parentNames)
            {
                if (SameName(name, "$None"))
                {
                    profile.parents.clear();
                    break;
                }
                for (std::size_t j = 0; j < profiles_.size(); ++j)
                {
                    if (j != i && (SameName(name, profiles_[j].name) || (SameName(name, "$Current") && j == inUse_)))
                    {
                        profile.parents.push_back(j);
                    }
                }
            }
        }
    }

    const Settings::Profile& Settings::InUse() const
    {
        return profiles_[inUse_];
    }

    std::string Settings::SectionName(std::string_view kind) const
    {
        return std::format("Profiles.{}.{}", InUse().name, kind);
    }

    bool Settings::Has(const Profile& profile, std::optional<bool> Profile::*flag, int depth) const
    {
        if (profile.*flag || depth > kDeepest)
        {
            return (profile.*flag).value_or(false);
        }
        return std::ranges::any_of(profile.parents,
                                   [&](std::size_t parent) { return Has(profiles_[parent], flag, depth + 1); });
    }

    bool Settings::IsListed(std::string_view mod, std::vector<std::string> Profile::*list) const
    {
        const std::string name = Normalize(mod);
        const auto has = [&](const Profile& profile)
        {
            return std::ranges::any_of(profile.*list, [&](const std::string& pattern) { return Matches(pattern, name); });
        };
        return has(InUse()) ||
               std::ranges::any_of(InUse().parents, [&](std::size_t parent) { return has(profiles_[parent]); });
    }

    bool Settings::Inherits(const Profile& profile, const Profile& from, int depth) const
    {
        return depth <= kDeepest &&
               std::ranges::any_of(profile.parents,
                                   [&](std::size_t parent)
                                   {
                                       return &profiles_[parent] == &from || Inherits(profiles_[parent], from, depth + 1);
                                   });
    }

    bool Settings::IsTaken(std::string_view mod) const
    {
        const std::string name = Normalize(mod);
        const auto owns = [&](const Profile& profile)
        {
            return std::ranges::any_of(profile.exclusive,
                                       [&](const std::string& pattern) { return Matches(pattern, name); });
        };
        if (owns(InUse()))
        {
            return false;
        }
        bool taken = false;
        for (const Profile& profile : profiles_)
        {
            if (owns(profile))
            {
                if (Inherits(InUse(), profile))
                {
                    return false;
                }
                taken = true;
            }
        }
        return taken;
    }

    bool Settings::IgnoresAll() const
    {
        return Has(InUse(), &Profile::ignoresAll);
    }

    bool Settings::IsOn(std::string_view mod) const
    {
        if (IgnoresAll() || IsTaken(mod))
        {
            return false;
        }
        if (Has(InUse(), &Profile::excludesAll))
        {
            return IsListed(mod, &Profile::included);
        }
        return !IsListed(mod, &Profile::ignored) && Priority(mod) != 0;
    }

    int Settings::Priority(std::string_view mod) const
    {
        const std::string name = Normalize(mod);
        const auto find = [&](const Profile& profile) -> const int*
        {
            const auto found = std::ranges::find(profile.priorities, name, &std::pair<std::string, int>::first);
            return found == profile.priorities.end() ? nullptr : &found->second;
        };
        if (const int* own = find(InUse()))
        {
            return *own;
        }
        for (const std::size_t parent : InUse().parents)
        {
            if (const int* inherited = find(profiles_[parent]))
            {
                return *inherited;
            }
        }
        return kDefaultPriority;
    }

    int Settings::HighestPriority() const
    {
        return highestPriority_;
    }

    template <class Change, class Check>
    bool Settings::Try(const Change& change, const Check& check)
    {
        Settings before = *this;
        change(files_[File()]);
        Read();
        if (!check())
        {
            *this = std::move(before);
            return false;
        }
        return true;
    }

    bool Settings::TurnOn(std::string_view mod, bool on)
    {
        if (IsOn(mod) == on)
        {
            return true;
        }
        if (!CanBeWritten(mod))
        {
            return false;
        }
        // Usually the file lists the mods that are off. With ExcludeAllMods it lists those that are on.
        const bool listsOn = Has(InUse(), &Profile::excludesAll);
        return Try(
            [&](IniText& file)
            {
                const std::string list = SectionName(listsOn ? "IncludeMods" : "IgnoreMods");
                if (on == listsOn)
                {
                    file.Put(list, mod, "");
                }
                else
                {
                    file.Remove(list, mod);
                }
                if (on && Priority(mod) == 0) // which also means off
                {
                    file.Remove(SectionName("Priority"), mod);
                }
            },
            [&] { return IsOn(mod) == on; });
    }

    bool Settings::SetPriority(std::string_view mod, int priority)
    {
        priority = std::clamp(priority, 1, highestPriority_);
        if (Priority(mod) == priority)
        {
            return true;
        }
        if (!CanBeWritten(mod))
        {
            return false;
        }
        return Try(
            [&](IniText& file)
            {
                const std::string section = SectionName("Priority");
                if (priority == kDefaultPriority)
                {
                    file.Remove(section, mod);
                }
                else
                {
                    file.Put(section, mod, std::to_string(priority));
                }
            },
            [&] { return Priority(mod) == priority; });
    }

    std::size_t Settings::File() const
    {
        return InUse().file;
    }

    std::string Settings::Text() const
    {
        return files_[File()].Text();
    }
}
