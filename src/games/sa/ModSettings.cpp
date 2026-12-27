#include "games/sa/ModSettings.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <ios>

#include "core/Log.h"
#include "core/Module.h"

namespace parallax::sa::mod_settings
{
    namespace
    {
        using nlohmann::json;

        struct Settings
        {
            bool mapFog = true;
            bool mapTerritories = true;
        };

        std::filesystem::path File()
        {
            return AssetDirectory() / "settings.json";
        }

        Settings Load()
        {
            Settings settings;
            std::ifstream file(File());
            if (!file)
            {
                return settings; // the player has never changed anything
            }
            const json root = json::parse(file, nullptr, false);
            if (!root.is_object())
            {
                log::Warning("settings.json is damaged: ignored");
                return settings;
            }
            const auto read = [&root](const char* name, bool& value)
            {
                if (const auto found = root.find(name); found != root.end() && found->is_boolean())
                {
                    value = found->get<bool>();
                }
            };
            read("mapFog", settings.mapFog);
            read("mapTerritories", settings.mapTerritories);
            return settings;
        }

        void Save(const Settings& settings)
        {
            std::ofstream file(File(), std::ios::trunc);
            file << json{{"mapFog", settings.mapFog}, {"mapTerritories", settings.mapTerritories}}.dump(4) << '\n';
            if (!file)
            {
                log::Warning("Couldn't save the mod's settings to {}", log::ToUtf8(File()));
            }
        }

        // Read from the file on first use (see Log.cpp for why this is a function).
        Settings& Current()
        {
            static Settings settings = Load();
            return settings;
        }

        void Change(bool Settings::*setting, bool value)
        {
            if (Current().*setting != value)
            {
                Current().*setting = value;
                Save(Current());
            }
        }
    }

    bool MapFog()
    {
        return Current().mapFog;
    }

    void SetMapFog(bool on)
    {
        Change(&Settings::mapFog, on);
    }

    bool MapTerritories()
    {
        return Current().mapTerritories;
    }

    void SetMapTerritories(bool on)
    {
        Change(&Settings::mapTerritories, on);
    }
}
