// The statistics of the running game, as the game itself puts them into words: 232 lines in eight sections, of which it
// shows those that mean something yet.

#pragma once

#include <optional>
#include <string>
#include <vector>

namespace parallax::sa::stats
{
    // In the order of the game's own pages.
    enum class Section
    {
        Player,
        Money,
        Weapons,
        Crimes,
        Gangs,
        Achievements,
        Missions,
        Misc,
    };

    struct Line
    {
        int id = 0; // eStats; 0 for a line without a number of its own
        std::string label;
        std::string value;          // empty for a heading
        std::optional<float> share; // from 0 to 1, for what has a full measure: "12 / 50", a skill
    };

    std::vector<Line> Read(Section section);

    // The numbers of some lines, from eStats, for what the overview and the CJ tab show and for grouping.
    inline constexpr int kFat = 21;
    inline constexpr int kStamina = 22;
    inline constexpr int kMuscle = 23;
    inline constexpr int kSexAppeal = 25;
    inline constexpr int kRespect = 64;
    inline constexpr int kGirlfriends = 184;
    inline constexpr int kTerritoriesHeld = 236;
    inline constexpr int kProgress = 0;
    inline constexpr int kPlayingTime = 320;
    inline constexpr int kDaysPassed = 134;
    inline constexpr int kMissionsPassed = 147;
    inline constexpr int kUniqueJumps = 145;
    inline constexpr int kSnapshots = 231;
    inline constexpr int kHorseshoes = 241;
    inline constexpr int kOysters = 243;
    inline constexpr int kTags = 322;
    inline constexpr int kFirstRace = 258;
    inline constexpr int kLastRace = 301;
    inline constexpr int kFirstWeaponSkill = 69;
    inline constexpr int kLastWeaponSkill = 78;
}
