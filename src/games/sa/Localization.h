// The mod's texts: its own ones in seven languages, and those of the game.
//
// Every piece of the mod's text is written next to where it is used, in all languages at once:
//
//     constexpr Text kBack{"BACK", "RETOUR", "ZURÜCK", "INDIETRO", "ATRÁS", "НАЗАД", "НАЗАД"};
//     painter.DrawString(position, Tr(kBack), style);
//
// The language follows the game's setting. The game has no Ukrainian and no Russian, so these two come from Menu
// Language in the settings, or from the game itself if a translation has made it Russian.
//
// Key names on key caps (ENTER, BACKSPACE) stay in English in every language: they name the keys
// printed on the keyboard.

#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "games/sa/Letters.h" // Upper

namespace parallax::sa::localization
{
    enum class Language
    {
        // The game's languages, in the order the game numbers them (eLanguage).
        English,
        French,
        German,
        Italian,
        Spanish,
        // Only in the mod.
        Ukrainian,
        Russian,
    };

    struct Text
    {
        std::string_view english;
        std::string_view french;
        std::string_view german;
        std::string_view italian;
        std::string_view spanish;
        std::string_view ukrainian;
        std::string_view russian;

        // For options without such a text.
        constexpr Text() = default;

        // All seven or none: the compiler finds a language that was forgotten.
        constexpr Text(std::string_view en, std::string_view fr, std::string_view de, std::string_view it,
                       std::string_view es, std::string_view uk, std::string_view ru)
            : english(en), french(fr), german(de), italian(it), spanish(es), ukrainian(uk), russian(ru)
        {
        }
    };

    // The same text in every language, for names such as "HUD" or a language's own name.
    constexpr Text Same(std::string_view text)
    {
        return {text, text, text, text, text, text, text};
    }

    // The same text in all languages with Latin letters.
    constexpr Text Same(std::string_view latin, std::string_view ukrainian, std::string_view russian)
    {
        return {latin, latin, latin, latin, latin, ukrainian, russian};
    }

    // The language of the mod.
    Language Current();

    // The language chosen in the game's settings.
    Language OfGame();

    // The text in the current language.
    std::string_view Tr(const Text& text);

    // Text of the game itself, in UTF-8.
    std::string FromGame(std::string_view text);

    // A name that the game has under this key, such as that of a district, in the current language: the mod has the
    // names in Ukrainian and Russian itself. See assets/translations.
    std::string GameName(const std::string& key);

    // The same, but only if the mod has it: nothing while the game's own text is the right one.
    std::optional<std::string> OwnName(const std::string& key);

    // The game's texts are Russian already.
    bool GameIsRussian();
}
