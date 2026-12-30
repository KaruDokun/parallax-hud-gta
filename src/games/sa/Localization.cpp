#include "games/sa/Localization.h"

#include <plugin.h>
#include <CMenuManager.h>
#include <CText.h>

#include <format>

#include "core/Log.h"
#include "games/sa/ModSettings.h"
#include "games/sa/Translations.h"

namespace parallax::sa::localization
{
    namespace
    {
        // The game has one letter table for all its texts, but the player can change the language, and a translation
        // may replace only one of them. So the name of Los Santos is looked up every time, and read anew when it is
        // another one than before.
        Letters LoadedLetters()
        {
            static std::string known;
            static Letters letters = Letters::Game;
            const std::string_view losSantos = TheText.Get("LA");
            if (losSantos == known)
            {
                return letters;
            }
            known = losSantos;
            letters = RecognizeLetters(losSantos);
            if (letters == Letters::SanLtd)
            {
                log::Info("The game's texts are in Russian, in the letters of SanLtd Team");
            }
            else if (letters == Letters::Unknown)
            {
                std::string bytes;
                for (const char letter : losSantos)
                {
                    bytes += std::format(" {:02X}", static_cast<unsigned char>(letter));
                }
                log::Warning("The game's texts are in a translation that the mod doesn't know, so names on the map "
                             "can look wrong. Los Santos is:{}", bytes);
            }
            return letters;
        }

        // A translation of the game into Portuguese replaces the texts of another language and leaves its number, so only
        // the texts tell. "Yes" is another word in each of the game's own languages.
        bool GameIsPortuguese()
        {
            const std::string_view yes = TheText.Get("FEM_YES");
            return yes == "SIM" || yes == "Sim";
        }
    }

    Language OfGame()
    {
        const int language = FrontEndMenuManager.m_nPrefsLanguage;
        if (language < static_cast<int>(Language::English) || language > static_cast<int>(Language::Spanish))
        {
            return Language::English;
        }
        return static_cast<Language>(language);
    }

    bool GameIsRussian()
    {
        return LoadedLetters() == Letters::SanLtd;
    }

    Language Current()
    {
        switch (mod_settings::MenuLanguage())
        {
        case mod_settings::Menus::English:
            return Language::English;
        case mod_settings::Menus::Ukrainian:
            return Language::Ukrainian;
        case mod_settings::Menus::Russian:
            return Language::Russian;
        case mod_settings::Menus::Portuguese:
            return Language::Portuguese;
        case mod_settings::Menus::LikeGame:
            break;
        }
        if (GameIsRussian())
        {
            return Language::Russian;
        }
        return GameIsPortuguese() ? Language::Portuguese : OfGame();
    }

    std::string_view Tr(const Text& text)
    {
        switch (Current())
        {
        case Language::English:
            break;
        case Language::French:
            return text.french;
        case Language::German:
            return text.german;
        case Language::Italian:
            return text.italian;
        case Language::Spanish:
            return text.spanish;
        case Language::Ukrainian:
            return text.ukrainian;
        case Language::Russian:
            return text.russian;
        case Language::Portuguese:
            return text.portuguese;
        }
        return text.english;
    }

    std::string FromGame(std::string_view text)
    {
        return Decode(text, LoadedLetters());
    }

    std::optional<std::string> OwnName(const std::string& key)
    {
        const Language language = Current();
        // A translated game knows better what it calls its places.
        if (language == Language::Russian && GameIsRussian())
        {
            return std::nullopt;
        }
        if (const translations::Translation* translation = translations::For(language))
        {
            if (const auto name = translation->names.find(key); name != translation->names.end())
            {
                return name->second;
            }
        }
        return std::nullopt;
    }

    std::string GameName(const std::string& key)
    {
        if (std::optional<std::string> name = OwnName(key))
        {
            return *std::move(name);
        }
        return FromGame(TheText.Get(key.c_str()));
    }
}
