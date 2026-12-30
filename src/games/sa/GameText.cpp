#include "games/sa/GameText.h"

#include <plugin.h>
#include <CControllerConfigManager.h>

#include <cstddef>
#include <optional>
#include <utility>

#include "core/render/Font.h"
#include "games/sa/ButtonPicture.h"
#include "games/sa/Fonts.h"
#include "games/sa/GamepadActions.h"
#include "games/sa/KeyBindings.h"
#include "games/sa/KeyboardPicture.h"
#include "games/sa/Localization.h"
#include "games/sa/MenuKeys.h"

namespace parallax::sa::game_text
{
    namespace
    {
        using gamepad::Button;
        using render::Color;
        using render::Painter;
        using render::TextStyle;

        constexpr Color kWhite = render::colors::kWhite;
        constexpr keyboard_picture::CapStyle kCap{kWhite, Color::FromHex(0x16201A), Color::FromHex(0x16201A)};

        constexpr float kKeyShare = 0.94f; // the height of a key, in parts of the line

        // The game's colors, lighter: on the green background of the menus its red and blue would be hard to read.
        std::optional<Color> ColorOf(std::string_view mark)
        {
            if (mark.size() != 1)
            {
                return std::nullopt;
            }
            switch (mark.front())
            {
            case 'r':
            case 'R':
                return Color::FromHex(0xFF9C8A);
            case 'g':
            case 'G':
                return Color::FromHex(0xB9EE8C);
            case 'b':
            case 'B':
                return Color::FromHex(0xA9D4F5);
            case 'y':
            case 'Y':
                return Color::FromHex(0xF2C744);
            case 'p':
            case 'P':
                return Color::FromHex(0xE0BCF2);
            case 's':
            case 'S':
            case 'w':
            case 'W':
            case 'l':
                return kWhite;
            default:
                return std::nullopt;
            }
        }

        Button ButtonMark(std::string_view mark)
        {
            if (mark == "x")
            {
                return Button::A;
            }
            if (mark == "o")
            {
                return Button::B;
            }
            if (mark == "q")
            {
                return Button::X;
            }
            if (mark == "t")
            {
                return Button::Y;
            }
            return Button::None;
        }

        std::string_view ArrowMark(std::string_view mark)
        {
            if (mark == "<")
            {
                return "\u2190";
            }
            if (mark == "u")
            {
                return "\u2191";
            }
            if (mark == ">")
            {
                return "\u2192";
            }
            if (mark == "d")
            {
                return "\u2193";
            }
            return {};
        }

        // The action with this name, or -1.
        int ActionNamed(std::string_view name)
        {
            constexpr int kActionCount = 59;
            for (int action = 0; action < kActionCount; ++action)
            {
                if (name == ControlsManager.m_aszEventNames[action])
                {
                    return action;
                }
            }
            return -1;
        }

        TextStyle StyleOf(const Word& word, float size, float opacity)
        {
            const bool colored = word.color.r != kWhite.r || word.color.g != kWhite.g || word.color.b != kWhite.b;
            return {colored ? fonts::TextMedium() : fonts::Text(), size, word.color.Faded(opacity), 0.0f};
        }

        // What a key looks like at the moment: the player may take the gamepad at any time.
        Button ButtonOf(const Word& word)
        {
            if (word.button != Button::None)
            {
                return word.button;
            }
            return word.action >= 0 && menu_keys::ByGamepad() ? gamepad_actions::ButtonOf(word.action) : Button::None;
        }

        std::optional<key_bindings::Input> KeyOf(const Word& word)
        {
            const key_bindings::Inputs inputs = key_bindings::InputsOf(word.action);
            return inputs.count > 0 ? std::optional(inputs.list[0]) : std::nullopt;
        }

        bool IsKey(const Word& word)
        {
            return word.action >= 0 || word.button != Button::None;
        }

        float WidthOf(const Painter& painter, const Word& word, float size, float keyHeight)
        {
            if (!IsKey(word))
            {
                return painter.MeasureString(word.text, StyleOf(word, size, 1.0f));
            }
            if (const Button button = ButtonOf(word); button != Button::None)
            {
                return button_picture::Width(painter, button, menu_keys::ButtonStyle(), keyHeight);
            }
            if (const auto key = KeyOf(word))
            {
                return keyboard_picture::CapWidth(painter, *key, keyHeight);
            }
            return keyboard_picture::TextCapWidth(painter, "?", keyHeight);
        }
    }

    std::vector<Word> Parse(std::string_view text)
    {
        std::vector<Word> words;
        Color color = kWhite;
        std::string letters; // of the word that is being read
        bool space = false;
        bool line = false;

        const auto add = [&](Word word)
        {
            word.color = color;
            word.spaceBefore = space;
            word.lineBefore = line;
            words.push_back(std::move(word));
            space = line = false;
        };
        const auto finishWord = [&]
        {
            if (!letters.empty())
            {
                add({.text = localization::FromGame(letters)});
                letters.clear();
            }
        };

        std::size_t i = 0;
        while (i < text.size())
        {
            const char letter = text[i];
            if (letter == ' ')
            {
                finishWord();
                space = true;
                ++i;
                continue;
            }
            const std::size_t end = letter == '~' ? text.find('~', i + 1) : std::string_view::npos;
            if (end == std::string_view::npos)
            {
                letters += letter;
                ++i;
                continue;
            }

            const std::string_view mark = text.substr(i + 1, end - i - 1);
            i = end + 1;
            if (mark == "n" || mark == "N")
            {
                finishWord();
                line = true;
            }
            else if (const std::optional<Color> next = ColorOf(mark))
            {
                finishWord();
                color = *next;
            }
            else if (const std::string_view arrow = ArrowMark(mark); !arrow.empty())
            {
                finishWord();
                add({.text = std::string(arrow)});
            }
            else if (const Button button = ButtonMark(mark); button != Button::None)
            {
                finishWord();
                add({.button = button});
            }
            else if (const int action = ActionNamed(mark); action >= 0)
            {
                finishWord();
                add({.action = action});
            }
            // The rest changes nothing here: ~k~ before the name of an action, ~z~ before a spoken line, ~h~.
        }
        finishWord();
        return words;
    }

    Paragraph::Paragraph(const Painter& painter, std::vector<Word> words, float size, float lineHeight, float width)
        : words_(std::move(words)), size_(size), lineHeight_(lineHeight)
    {
        const float keyHeight = lineHeight * kKeyShare;
        const float space = painter.MeasureString("n n", {fonts::Text(), size}) - painter.MeasureString("nn", {fonts::Text(), size});
        places_.reserve(words_.size());

        // Words without a space between them stay together: "~r~car~w~." is one word in two colors.
        float x = 0.0f;
        int line = 0;
        std::size_t first = 0;
        while (first < words_.size())
        {
            std::size_t last = first + 1;
            float group = WidthOf(painter, words_[first], size, keyHeight);
            while (last < words_.size() && !words_[last].spaceBefore && !words_[last].lineBefore)
            {
                group += WidthOf(painter, words_[last], size, keyHeight);
                ++last;
            }

            const bool isKey = IsKey(words_[first]) || (first > 0 && IsKey(words_[first - 1]));
            const float gap = x > 0.0f && words_[first].spaceBefore ? space * (isKey ? 1.4f : 1.0f) : 0.0f;
            if (words_[first].lineBefore || (x > 0.0f && x + gap + group > width))
            {
                ++line;
                x = 0.0f;
            }
            else
            {
                x += gap;
            }
            for (; first < last; ++first)
            {
                places_.push_back({x, line});
                x += WidthOf(painter, words_[first], size, keyHeight);
            }
        }
        lines_ = line + 1;
    }

    float Paragraph::Height() const
    {
        return static_cast<float>(lines_) * lineHeight_;
    }

    void Paragraph::Draw(Painter& painter, render::Vec2 topLeft, float opacity) const
    {
        const float keyHeight = lineHeight_ * kKeyShare;
        const float keyTop = (lineHeight_ - keyHeight) * 0.5f;
        for (std::size_t i = 0; i < words_.size(); ++i)
        {
            const Word& word = words_[i];
            const float x = topLeft.x + places_[i].x;
            const float y = topLeft.y + static_cast<float>(places_[i].line) * lineHeight_;
            if (!IsKey(word))
            {
                painter.DrawStringInRect({x, y, x, y + lineHeight_}, word.text, StyleOf(word, size_, opacity),
                                         render::TextAlign::Left);
            }
            else if (const Button button = ButtonOf(word); button != Button::None)
            {
                button_picture::Draw(painter, {x, y + keyTop}, button, menu_keys::ButtonStyle(), keyHeight, opacity);
            }
            else if (const auto key = KeyOf(word))
            {
                keyboard_picture::DrawCap(painter, {x, y + keyTop}, *key, keyHeight, kCap, opacity);
            }
            else
            {
                keyboard_picture::DrawTextCap(painter, {x, y + keyTop}, "?", keyHeight, kCap, opacity);
            }
        }
    }
}
