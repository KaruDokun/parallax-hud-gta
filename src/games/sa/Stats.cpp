#include "games/sa/Stats.h"

#include <plugin.h>
#include <CStats.h>
#include <CText.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string_view>
#include <system_error>
#include <utility>

#include "games/sa/Localization.h"

namespace parallax::sa::stats
{
    namespace
    {
        // CStats::ConstructStatLine puts one line of a page into words. For a line that doesn't exist it returns how many
        // there are.
        constexpr std::uintptr_t kConstructStatLine = 0x55A780;
        constexpr int kNoSuchLine = 99999;
        // Where it leaves the words, and the key of the text that it took last: "STAT160" for the label of statistic 160.
        constexpr std::uintptr_t kLabel = 0xC1B100;
        constexpr std::uintptr_t kValue = 0xC1AED8;
        constexpr std::uintptr_t kKey = 0xB71670;
        // The number of a statistic that the stock page draws as a bar, or 0. It goes up to 1000 then.
        constexpr std::uintptr_t kBar = 0xB794CC;
        constexpr float kFullBar = 1000.0f;

        const char* TextAt(std::uintptr_t address)
        {
            return reinterpret_cast<const char*>(address);
        }

        std::string_view Trim(std::string_view text)
        {
            while (!text.empty() && text.front() == ' ')
            {
                text.remove_prefix(1);
            }
            while (!text.empty() && text.back() == ' ')
            {
                text.remove_suffix(1);
            }
            return text;
        }

        // The number at the end of a key, such as 160 for "STAT160"; nothing for another kind of key.
        std::optional<int> NumberOf(std::string_view key, std::string_view kind)
        {
            if (!key.starts_with(kind))
            {
                return std::nullopt;
            }
            key.remove_prefix(kind.size());
            int number = 0;
            const auto [end, error] = std::from_chars(key.data(), key.data() + key.size(), number);
            return error == std::errc() && end == key.data() + key.size() ? std::optional(number) : std::nullopt;
        }

        // 18402 -> "18,402"
        std::string Grouped(std::string digits)
        {
            for (int place = static_cast<int>(digits.size()) - 3; place > 0; place -= 3)
            {
                digits.insert(static_cast<std::size_t>(place), ",");
            }
            return digits;
        }

        bool IsNumber(std::string_view text)
        {
            return !text.empty() && std::ranges::all_of(text, [](char letter) { return letter >= '0' && letter <= '9'; });
        }

        // The words that stand for a value, by their keys: the levels of the weapon skills, the gangs, the ranks of
        // pilots and the stunts. The mod has them in Ukrainian, Russian and Portuguese.
        std::string Translated(std::string value)
        {
            constexpr std::array kKeys{"WS_POOR", "WS_STD",  "WS_PRO",  "ST_GNG0", "ST_GNG1", "ST_GNG2", "ST_GNG3", "ST_GNG4",
                                       "ST_GNG5", "ST_GNG6", "ST_GNG7", "ST_PR01", "ST_PR02", "ST_PR03", "ST_PR04", "ST_PR05",
                                       "ST_PR06", "ST_PR07", "ST_PR08", "ST_PR09", "ST_PR10", "ST_PR11", "ST_PR12", "ST_PR13",
                                       "ST_PR14", "ST_PR15", "ST_PR16", "ST_PR17", "ST_PR18", "ST_PR19", "INSTUN",  "PRINST",
                                       "DBINST",  "DBPINS",  "TRINST",  "PRTRST",  "QUINST",  "PQUINS",  "NOSTUC"};
            for (const char* key : kKeys)
            {
                if (const std::optional<std::string> own = localization::OwnName(key))
                {
                    if (localization::FromGame(TheText.Get(key)) == value)
                    {
                        return *own;
                    }
                }
            }
            return value;
        }

        // Nothing if it is too large.
        std::optional<int> ToNumber(std::string_view digits)
        {
            int number = 0;
            const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), number);
            return error == std::errc{} && end == digits.data() + digits.size() ? std::optional(number) : std::nullopt;
        }

        // Makes the game's value easier to read, and finds out how full its measure is.
        void Improve(Line& line)
        {
            // "12 out of 50" becomes "12 / 50".
            const std::string_view value = line.value;
            const std::size_t firstSpace = value.find(' ');
            const std::size_t lastSpace = value.rfind(' ');
            if (firstSpace != std::string_view::npos && IsNumber(value.substr(0, firstSpace)) &&
                IsNumber(value.substr(lastSpace + 1)) && lastSpace > firstSpace)
            {
                const std::optional<int> part = ToNumber(value.substr(0, firstSpace));
                const std::optional<int> whole = ToNumber(value.substr(lastSpace + 1));
                if (part && whole) // a mod can count further than an int does
                {
                    line.share = *whole > 0 ? std::min(1.0f, static_cast<float>(*part) / static_cast<float>(*whole)) : 0.0f;
                    line.value = std::format("{} / {}", *part, *whole);
                }
                return;
            }
            if (IsNumber(value))
            {
                line.value = Grouped(line.value);
                return;
            }
            // "$18402.00": there are no cents in San Andreas.
            constexpr std::string_view kCents = ".00";
            if (value.starts_with('$') && value.ends_with(kCents))
            {
                line.value = '$' + Grouped(line.value.substr(1, line.value.size() - 1 - kCents.size()));
                return;
            }
            // In the game's fonts this letter looks like the sign for degrees. It is also behind the number of flips, by
            // mistake.
            if (value.ends_with('|'))
            {
                constexpr int kFlips = 141;
                line.value.pop_back();
                if (line.id != kFlips)
                {
                    line.value += "\u00B0";
                }
                return;
            }
            line.value = Translated(std::move(line.value));
        }

        std::string Percent(float share)
        {
            return std::format("{:.0f} %", share * 100.0f);
        }
    }

    std::vector<Line> Read(Section section)
    {
        const auto page = static_cast<unsigned char>(section);
        const auto construct = [page](int number)
        { return plugin::CallAndReturn<int, kConstructStatLine, int, unsigned char>(number, page); };

        std::vector<Line> lines;
        const int count = construct(kNoSuchLine);
        for (int i = 0; i < count; ++i)
        {
            construct(i);
            const std::string_view label = Trim(TextAt(kLabel));
            const std::string value = localization::FromGame(Trim(TextAt(kValue)));
            if (label.empty())
            {
                // The rest of the line above, which had no room beside its label.
                if (!lines.empty() && !value.empty())
                {
                    Line& above = lines.back();
                    above.value = above.value.empty() ? Translated(value) : above.value + " \u00B7 " + value;
                }
                continue;
            }

            const std::string key = TextAt(kKey);
            Line line;
            line.id = NumberOf(key, "STAT").value_or(0);
            line.label = localization::OwnName(key).value_or(localization::FromGame(label));
            line.value = value;
            if (const int bar = *reinterpret_cast<const std::uint16_t*>(kBar); bar != 0)
            {
                line.share = std::clamp(CStats::GetStatValue(static_cast<eStats>(bar)) / kFullBar, 0.0f, 1.0f);
                line.value = Percent(*line.share);
            }
            else if (const std::optional<int> weapon = NumberOf(key, "STWE"))
            {
                line.id = kFirstWeaponSkill + *weapon - 1;
                if (line.id <= kLastWeaponSkill)
                {
                    line.share = std::clamp(CStats::GetStatValue(static_cast<eStats>(line.id)) / kFullBar, 0.0f, 1.0f);
                }
                line.value = Translated(std::move(line.value));
            }
            else
            {
                Improve(line);
            }
            lines.push_back(std::move(line));
        }
        return lines;
    }
}
