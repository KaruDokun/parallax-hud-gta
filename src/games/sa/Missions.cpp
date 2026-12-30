#include "games/sa/Missions.h"

#include <plugin.h>
#include <CText.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <vector>

#include "core/Log.h"
#include "core/Module.h"
#include "games/sa/Localization.h"
#include "games/sa/Translations.h"

namespace parallax::sa::missions
{
    namespace
    {
        using nlohmann::json;

        struct Entry
        {
            std::string name; // in English, simplified
            std::string key;  // of the name in the game's texts
            std::string summary;
        };

        // A function-local static, constructed on first use (see Log.cpp for why).
        std::vector<Entry>& Missions()
        {
            static std::vector<Entry> missions;
            return missions;
        }

        // Lists of missions don't agree on capitals, punctuation and a leading "The", so names are compared
        // without them: "Nines And AK's" and "Nines and AKs" are the same mission.
        std::string Simplified(std::string_view name)
        {
            std::string simplified;
            for (const char letter : name)
            {
                if (letter >= 'A' && letter <= 'Z')
                {
                    simplified += static_cast<char>(letter - 'A' + 'a');
                }
                else if ((letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9'))
                {
                    simplified += letter;
                }
            }
            if (simplified.starts_with("the"))
            {
                simplified.erase(0, 3);
            }
            return simplified;
        }

        const Entry* Find(const std::string& saved)
        {
            const std::vector<Entry>& all = Missions();
            auto mission = std::ranges::find(all, Simplified(saved), &Entry::name);
            if (mission == all.end())
            {
                // Not English: perhaps the language that the game has now.
                mission = std::ranges::find_if(all, [&](const Entry& known)
                                               { return localization::FromGame(TheText.Get(known.key.c_str())) == saved; });
            }
            return mission != all.end() ? &*mission : nullptr;
        }

        // Nothing if the mod has no translation into the current language.
        const translations::Mission* Translated(const Entry& mission)
        {
            const translations::Translation* translation = translations::For(localization::Current());
            if (!translation)
            {
                return nullptr;
            }
            const auto found = translation->missions.find(mission.key);
            return found != translation->missions.end() ? &found->second : nullptr;
        }
    }

    void Install()
    {
        const std::filesystem::path path = AssetDirectory() / "missions.json";
        std::ifstream file(path);
        if (!file)
        {
            log::Warning("Mission summaries not found: {}", log::ToUtf8(path));
            return;
        }

        const json root = json::parse(file, nullptr, false, true); // comments are allowed
        if (!root.is_object() || !root.contains("missions") || !root["missions"].is_object())
        {
            log::Error("missions.json must be a JSON object with a \"missions\" object");
            return;
        }
        for (const auto& [name, mission] : root["missions"].items())
        {
            if (mission.is_object())
            {
                Missions().push_back({Simplified(name), mission.value("key", ""), mission.value("summary", "")});
            }
        }
        log::Info("Loaded {} missions", Missions().size());
    }

    std::string Name(const std::string& saved)
    {
        const Entry* mission = Find(saved);
        if (!mission)
        {
            return saved;
        }
        if (localization::Current() == localization::Language::Russian && localization::GameIsRussian())
        {
            return localization::FromGame(TheText.Get(mission->key.c_str()));
        }
        const translations::Mission* translated = Translated(*mission);
        return translated ? translated->name : saved;
    }

    std::string_view Summary(const std::string& saved)
    {
        const Entry* mission = Find(saved);
        if (!mission)
        {
            return {};
        }
        if (const translations::Mission* translated = Translated(*mission))
        {
            return translated->summary;
        }
        // The other languages have no summaries, and an English one fits only an English name.
        const bool english = localization::Current() == localization::Language::English;
        return english || Simplified(saved) == mission->name ? std::string_view(mission->summary) : std::string_view();
    }

    Mission First()
    {
        constexpr const char* kKey = "ITBEG";
        const std::string saved = localization::FromGame(TheText.Get(kKey)); // as a save would have it
        return {Name(saved), Summary(saved)};
    }
}
