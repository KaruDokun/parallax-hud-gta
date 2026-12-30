#include "core/Log.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

#include "core/Module.h"

namespace parallax::log
{
    namespace
    {
        namespace fs = std::filesystem;

        // Every log begins with this line. The logs of older versions don't have it, and they don't say how they ended.
        constexpr std::string_view kOpenedMark = "Log opened on ";

        // Ready before any code runs and never destroyed: other globals of the mod may write while they are made, and the
        // last lines come when Windows takes the mod away. Windows adds every line at the end of the file in one piece, so
        // threads need no lock. What is written stays in the file even if the game crashes right after.
        constinit HANDLE gFile = nullptr;

        const char* LevelName(Level level)
        {
            switch (level)
            {
            case Level::Info:
                return "info";
            case Level::Warning:
                return "warning";
            case Level::Error:
                return "error";
            case Level::Crash:
                return "crash";
            }
            return "unknown";
        }

        void Append(const char* text, std::size_t length)
        {
            DWORD written = 0;
            WriteFile(gFile, text, static_cast<DWORD>(length), &written, nullptr);
        }

        fs::path WithSuffix(const fs::path& path, const char* suffix)
        {
            fs::path result = path;
            result.replace_extension(suffix);
            result += path.extension();
            return result;
        }

        // Returns what the new log should say about it.
        std::string KeepOldLog(const fs::path& path)
        {
            std::string text;
            {
                std::ifstream file(path, std::ios::binary);
                if (!file)
                {
                    return {};
                }
                text.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
            }
            const bool brokeOff = EndingOf(text) == Ending::BrokeOff;
            const fs::path kept = WithSuffix(path, brokeOff ? ".crash" : ".previous");
            std::error_code error;
            fs::rename(path, kept, error);
            if (error)
            {
                return {};
            }
            return brokeOff ? "The game broke off last time: a crash, or somebody has ended the program. The log of it is " +
                                  ToUtf8(kept.filename())
                            : "The log of the last time is " + ToUtf8(kept.filename());
        }
    }

    Ending EndingOf(std::string_view text)
    {
        if (!text.contains(kOpenedMark))
        {
            return Ending::Unknown;
        }
        return text.contains(kClosedMark) && !text.contains(kCrashMark) ? Ending::Closed : Ending::BrokeOff;
    }

    void Open(std::string_view fileName)
    {
        const fs::path path = ModuleDirectory() / fileName;
        const std::string about = KeepOldLog(path);
        // Others may read the log while the game runs, and the next run may already put it aside.
        constexpr DWORD kShared = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
        const HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA, kShared, nullptr, CREATE_ALWAYS,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
        {
            return;
        }
        gFile = file;

        SYSTEMTIME time;
        GetLocalTime(&time);
        Info("{}{:04}-{:02}-{:02}", kOpenedMark, time.wYear, time.wMonth, time.wDay);
        if (!about.empty())
        {
            Info("{}", about);
        }
    }

    void Write(Level level, std::string_view message)
    {
        if (!gFile)
        {
            return;
        }
        SYSTEMTIME time;
        GetLocalTime(&time);
        const std::string line = std::format("[{:02}:{:02}:{:02}.{:03}] [{}] {}\n", time.wHour, time.wMinute,
                                             time.wSecond, time.wMilliseconds, LevelName(level), message);
        Append(line.data(), line.size());
    }

    void WriteSafely(Level level, const char* format, ...)
    {
        if (!gFile)
        {
            return;
        }
        SYSTEMTIME time;
        GetLocalTime(&time);
        char line[1100];
        constexpr int kRoom = static_cast<int>(sizeof(line)) - 1; // for the end of the line
        int length = std::snprintf(line, kRoom, "[%02d:%02d:%02d.%03d] [%s] ", time.wHour, time.wMinute, time.wSecond,
                                   time.wMilliseconds, LevelName(level));
        std::va_list values;
        va_start(values, format);
        const int more = std::vsnprintf(line + length, static_cast<std::size_t>(kRoom - length), format, values);
        va_end(values);
        length = std::min(length + std::max(more, 0), kRoom - 1); // a longer text was cut
        line[length] = '\n';
        Append(line, static_cast<std::size_t>(length) + 1);
    }
}
