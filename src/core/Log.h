// Plain-text log file for diagnosing problems without a debugger.
//
// Usage:
//     parallax::log::Open("ParallaxHUD.log");
//     parallax::log::Info("Detected {}", gameName);
//
// A player who sends a log has usually started the game again after the crash. So the log of the run before is kept under
// another name: as ParallaxHUD.crash.log if that run broke off, and as ParallaxHUD.previous.log otherwise.

#pragma once

#include <exception>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <utility>

namespace parallax::log
{
    enum class Level
    {
        Info,
        Warning,
        Error,
        Crash,
    };

    // Creates the log file next to the mod's own ASI and puts the one of the previous run aside.
    // Messages written before Open() or after a failed Open() are dropped.
    void Open(std::string_view fileName);

    // Appends one line: "[HH:MM:SS.mmm] [level] message". Safe to call from any thread.
    void Write(Level level, std::string_view message);

    // The same for the moments when nothing can be relied on: a crash, a program that ends, memory that is full. Takes no
    // memory and waits for no other thread. The format is that of printf, and a line can have 1000 letters.
    void WriteSafely(Level level, const char* format, ...);

    // The words by which the next run sees how this one has ended. The first one is written when the game closes in the
    // usual way, the second one with every crash.
    inline constexpr std::string_view kClosedMark = "The game closes";
    inline constexpr std::string_view kCrashMark = "CRASH: ";

    enum class Ending
    {
        Unknown, // from an older version of the mod
        Closed,
        BrokeOff, // a crash, or somebody has ended the program
    };

    // How the run has ended that wrote this log.
    Ending EndingOf(std::string_view text);

    // Converts a path to UTF-8 for the log. Paths from the game arrive in the Windows ANSI code page,
    // so non-English folder names (such as a localized Documents folder) would otherwise be garbled.
    inline std::string ToUtf8(const std::filesystem::path& path)
    {
        const std::u8string text = path.u8string();
        return std::string(text.begin(), text.end());
    }

    // Writes the line, or at least its format if there is no memory for the rest: a log line never throws.
    template <class... Args>
    void Put(Level level, std::format_string<Args...> format, Args&&... args)
    {
        try
        {
            Write(level, std::format(format, std::forward<Args>(args)...));
        }
        catch (const std::exception&)
        {
            const std::string_view text = format.get();
            WriteSafely(level, "%.*s", static_cast<int>(text.size()), text.data());
        }
    }

    template <class... Args>
    void Info(std::format_string<Args...> format, Args&&... args)
    {
        Put(Level::Info, format, std::forward<Args>(args)...);
    }

    template <class... Args>
    void Warning(std::format_string<Args...> format, Args&&... args)
    {
        Put(Level::Warning, format, std::forward<Args>(args)...);
    }

    template <class... Args>
    void Error(std::format_string<Args...> format, Args&&... args)
    {
        Put(Level::Error, format, std::forward<Args>(args)...);
    }
}
