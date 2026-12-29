#include "doctest/doctest.h"

#include <string>

#include "core/ModLoaderSettings.h"

using parallax::mod_loader::IniText;
using parallax::mod_loader::Settings;

namespace
{
    // What Mod Loader writes for a new player, shortened.
    const std::string kFresh = "; Mod Loader Folder Config File\r\n"
                               "[Folder.Config]\r\n"
                               "Profile = Default   ; Profile to be used to configure mods\r\n"
                               "PriorityLimit = 100 ; Max allowed value\r\n"
                               "\r\n"
                               "[Profiles.Default.Config]\r\n"
                               "IgnoreAllMods  = false ; Ignores all mods.\r\n"
                               "ExcludeAllMods = false\r\n"
                               "\r\n"
                               "[Profiles.Default.Priority]\r\n"
                               "; The default priority is 50.\r\n"
                               ";MyMod=50\r\n"
                               "\r\n"
                               "[Profiles.Default.IgnoreMods]\r\n"
                               "; Put wildcard to mods to be ignored here\r\n"
                               "_ignore\r\n"
                               "\r\n"
                               "[Profiles.Default.IncludeMods]\r\n"
                               "; Put wildcard to mods to be included\r\n";

    std::string With(std::string text, std::string_view before, std::string_view after)
    {
        const std::size_t at = text.find(before);
        REQUIRE(at != std::string::npos);
        return text.replace(at, before.size(), after);
    }
}

TEST_CASE("an INI file is read as Mod Loader reads it")
{
    const IniText file("\xEF\xBB\xBF[One]\n"
                       " name = value with spaces ; comment\n"
                       "name = second\n"
                       "alone\n"
                       "; name = no\n"
                       "[ Two ] ; heading\n"
                       "a=b=c\n");
    CHECK(file.Find("One", "name") == "value with spaces");
    CHECK(file.Find("One", "alone") == "");
    CHECK(file.Find("Two", "a") == "b=c");
    CHECK_FALSE(file.Find("one", "name"));
    CHECK_FALSE(file.Find("Two", "name"));
}

TEST_CASE("a changed INI file keeps everything else")
{
    const std::string text = "; top\n[A]\nx = 1 ; why\n\n; about B\n[B]\ny\n";
    IniText file(text);
    CHECK(file.Text() == text);

    file.Put("a", "X", "2");
    CHECK(file.Text() == "; top\n[A]\nX = 2 ; why\n\n; about B\n[B]\ny\n");
    file.Put("B", "z", "");
    CHECK(file.Text() == "; top\n[A]\nX = 2 ; why\n\n; about B\n[B]\ny\nz\n");
    file.Remove("B", "Y");
    file.Remove("B", "nothing");
    CHECK(file.Text() == "; top\n[A]\nX = 2 ; why\n\n; about B\n[B]\nz\n");
    file.Put("C", "new", "3");
    CHECK(file.Text() == "; top\n[A]\nX = 2 ; why\n\n; about B\n[B]\nz\n\n[C]\nnew = 3\n");
}

TEST_CASE("a name in brackets isn't taken for a heading")
{
    IniText file("[A]\n");
    file.Put("A", "[HD] Roads [v2]", "");
    REQUIRE(file.Sections().size() == 1);
    REQUIRE(file.Sections()[0].entries.size() == 1);
    CHECK(file.Sections()[0].entries[0].name == "[HD] Roads [v2]");
    file.Remove("A", "[hd] roads [V2]");
    CHECK(file.Text() == "[A]\n");
}

TEST_CASE("a mod is turned off and on again")
{
    Settings settings(kFresh);
    CHECK(settings.IsOn("Cool Cars"));
    CHECK_FALSE(settings.IsOn("_ignore"));
    CHECK(settings.Priority("Cool Cars") == 50);

    REQUIRE(settings.TurnOn("Cool Cars", false));
    CHECK_FALSE(settings.IsOn("cool cars"));
    CHECK(settings.IsOn("Cool Cars 2"));
    CHECK(settings.File() == 0);
    CHECK(settings.Text() == With(kFresh, "_ignore\r\n", "_ignore\r\nCool Cars\r\n"));

    REQUIRE(settings.TurnOn("COOL CARS", true));
    CHECK(settings.Text() == kFresh);
}

TEST_CASE("a file that is missing or empty is filled")
{
    Settings settings("");
    CHECK(settings.IsOn("Mod"));
    REQUIRE(settings.TurnOn("Mod", false));
    CHECK(settings.Text() == "[Profiles.Default.IgnoreMods]\r\nMod\r\n");
    CHECK_FALSE(Settings(settings.Text()).IsOn("Mod"));
}

TEST_CASE("a mod gets another priority")
{
    Settings settings(kFresh);
    REQUIRE(settings.SetPriority("Roads", 70));
    CHECK(settings.Priority("roads") == 70);
    CHECK(settings.Text() == With(kFresh, ";MyMod=50\r\n", ";MyMod=50\r\nRoads = 70\r\n"));
    REQUIRE(settings.SetPriority("Roads", 1000));
    CHECK(settings.Priority("Roads") == 100);
    REQUIRE(settings.SetPriority("Roads", 0)); // 0 would turn the mod off
    CHECK(settings.Priority("Roads") == 1);
    REQUIRE(settings.SetPriority("Roads", 50));
    CHECK(settings.Text() == kFresh);
}

TEST_CASE("a mod with priority 0 is off, and turning it on takes the priority away")
{
    Settings settings(With(kFresh, ";MyMod=50", "MyMod=0"));
    CHECK_FALSE(settings.IsOn("MyMod"));
    REQUIRE(settings.TurnOn("MyMod", true));
    CHECK(settings.IsOn("MyMod"));
    CHECK(settings.Priority("MyMod") == 50);
    CHECK(settings.Text() == With(kFresh, ";MyMod=50\r\n", ""));
}

TEST_CASE("a pattern that covers a mod stays")
{
    const std::string text = With(kFresh, "_ignore", "HD*\r\n?old\r\n*test\r\n*a*b");
    Settings settings(text);
    CHECK_FALSE(settings.IsOn("HD Roads"));
    CHECK_FALSE(settings.IsOn("Gold"));
    CHECK_FALSE(settings.IsOn("My Test"));
    CHECK(settings.IsOn("Golden"));
    CHECK(settings.IsOn("xaxb")); // Mod Loader doesn't know a second *
    CHECK_FALSE(settings.TurnOn("HD Roads", true));
    CHECK(settings.Text() == text);

    // A line of the mod's own isn't enough either.
    REQUIRE(settings.TurnOn("Plain", false));
    REQUIRE(settings.TurnOn("Plain", true));
    CHECK(settings.Text() == text);
}

TEST_CASE("with ExcludeAllMods the file lists the mods that are on")
{
    const std::string text = With(kFresh, "ExcludeAllMods = false", "ExcludeAllMods = true");
    Settings settings(text);
    CHECK_FALSE(settings.IsOn("Mod"));
    REQUIRE(settings.TurnOn("Mod", true));
    CHECK(settings.IsOn("Mod"));
    CHECK(settings.Text() == text + "Mod\r\n");
    REQUIRE(settings.TurnOn("Mod", false));
    CHECK(settings.Text() == text);
}

TEST_CASE("with IgnoreAllMods nothing can be turned on")
{
    Settings settings(With(kFresh, "IgnoreAllMods  = false", "IgnoreAllMods = true"));
    CHECK(settings.IgnoresAll());
    CHECK_FALSE(settings.IsOn("Mod"));
    CHECK_FALSE(settings.TurnOn("Mod", true));
}

TEST_CASE("the profile in use decides, wherever it is")
{
    const std::string main = With(kFresh, "Profile = Default", "Profile = gangs");
    const std::string gangs = "[Profiles.Gangs.IgnoreMods]\nPolice\n";
    Settings settings(main, {"[Profiles.Other.IgnoreMods]\nMod\n", gangs});
    CHECK(settings.File() == 2);
    CHECK(settings.IsOn("Mod"));
    CHECK(settings.IsOn("_ignore"));
    CHECK_FALSE(settings.IsOn("Police"));
    REQUIRE(settings.TurnOn("Mod", false));
    CHECK(settings.Text() == gangs + "Mod\n");

    // Mod Loader falls back to the default profile.
    CHECK_FALSE(Settings(main).IsOn("_ignore"));
}

TEST_CASE("a profile takes settings over from its parents")
{
    const std::string main = "[Folder.Config]\nProfile = Mine\n"
                             "[Profiles.Mine.Config]\nParents = Base, $None\n"
                             "[Profiles.Base.IgnoreMods]\nPolice\n"
                             "[Profiles.Base.Priority]\nRoads = 80\n";
    CHECK(Settings(main).IsOn("Police"));

    Settings settings(With(main, ", $None", ""));
    CHECK_FALSE(settings.IsOn("Police"));
    CHECK_FALSE(settings.TurnOn("Police", true));
    CHECK(settings.Priority("Roads") == 80);
    CHECK_FALSE(settings.SetPriority("Roads", 50)); // for Mod Loader that means "no own priority"
    REQUIRE(settings.SetPriority("Roads", 60));
    CHECK(settings.Priority("Roads") == 60);
}

TEST_CASE("a mod that another profile has for itself stays off")
{
    const std::string main = "[Profiles.Default.Config]\nIgnoreAllMods = 0\n[Profiles.Online.ExclusiveMods]\nSA-MP\n";
    Settings settings(main);
    CHECK_FALSE(settings.IsOn("SA-MP"));
    CHECK_FALSE(settings.TurnOn("SA-MP", true));
    CHECK(settings.IsOn("Mod"));
    CHECK(Settings(main + "[Profiles.Default.ExclusiveMods]\nsa-mp\n").IsOn("SA-MP"));
}

TEST_CASE("Mod Loader notices changes unless it is told not to")
{
    using parallax::mod_loader::NoticesChanges;
    CHECK(NoticesChanges(""));
    CHECK(NoticesChanges("[Config]\nEnableMenu = false\nAutoRefresh = true\n"));
    CHECK_FALSE(NoticesChanges("[Config]\nAutoRefresh = False ; why\n"));
    CHECK_FALSE(NoticesChanges("[Config]\nAutoRefresh = 0\n"));
}

TEST_CASE("names that would break the file are refused")
{
    Settings settings(kFresh);
    CHECK(parallax::mod_loader::CanBeWritten("Cars"));
    CHECK_FALSE(parallax::mod_loader::CanBeWritten(""));
    CHECK_FALSE(settings.TurnOn("Cars; and more", false));
    CHECK_FALSE(settings.SetPriority("a=b", 60));
    CHECK(settings.Text() == kFresh);
    REQUIRE(settings.TurnOn("[HD] Roads [v2]", false));
    CHECK_FALSE(Settings(settings.Text()).IsOn("[hd] roads [v2]"));
}
