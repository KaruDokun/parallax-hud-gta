#include "games/sa/Localization.h"

#include <plugin.h>
#include <CMenuManager.h>
#include <CText.h>

#include <format>

#include "core/Log.h"

namespace parallax::sa::localization
{
    namespace
    {
        // The game has one letter table for all its texts, but the player can change the language, and a translation
        // may replace only one of them. So the letters are recognized anew each time: it is one search in a table.
        Letters LoadedLetters()
        {
            const std::string_view losSantos = TheText.Get("LA");
            const Letters letters = RecognizeLetters(losSantos);
            static Letters known = Letters::Game;
            if (letters != known)
            {
                known = letters;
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
            }
            return letters;
        }
    }

    Language Current()
    {
        const int language = FrontEndMenuManager.m_nPrefsLanguage;
        if (language < static_cast<int>(Language::English) || language > static_cast<int>(Language::Spanish))
        {
            return Language::English;
        }
        return static_cast<Language>(language);
    }

    std::string_view Tr(const Text& text)
    {
        std::string_view translated;
        switch (Current())
        {
        case Language::English:
            break;
        case Language::French:
            translated = text.french;
            break;
        case Language::German:
            translated = text.german;
            break;
        case Language::Italian:
            translated = text.italian;
            break;
        case Language::Spanish:
            translated = text.spanish;
            break;
        }
        return translated.empty() ? text.english : translated;
    }

    std::string FromGame(std::string_view text)
    {
        return Decode(text, LoadedLetters());
    }
}
