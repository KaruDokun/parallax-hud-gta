#include "core/LoadedFiles.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <psapi.h>

#include <algorithm>
#include <cstddef>
#include <ctime>
#include <filesystem>
#include <format>
#include <optional>
#include <string_view>
#include <tuple>

#include "core/Log.h"
#include "core/Module.h"

#pragma comment(lib, "version.lib")

namespace parallax
{
    namespace
    {
        std::wstring PathOf(HMODULE module)
        {
            std::wstring path(32'768, L'\0'); // Windows has no longer ones
            path.resize(GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size())));
            return path;
        }

        // What follows after the folder, if the file is in it.
        std::optional<std::wstring_view> After(std::wstring_view folder, std::wstring_view path)
        {
            const bool isInside = !folder.empty() && path.size() > folder.size() && path[folder.size()] == L'\\' &&
                                  _wcsnicmp(path.data(), folder.data(), folder.size()) == 0;
            return isInside ? std::optional(path.substr(folder.size() + 1)) : std::nullopt;
        }

        std::string VersionOf(const std::wstring& path)
        {
            DWORD unused = 0;
            const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &unused);
            std::vector<std::byte> data(size);
            VS_FIXEDFILEINFO* info = nullptr;
            UINT length = 0;
            if (size == 0 || !GetFileVersionInfoW(path.c_str(), 0, size, data.data()) ||
                !VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&info), &length) || length < sizeof(*info))
            {
                return {};
            }
            return std::format("{}.{}.{}.{}", HIWORD(info->dwFileVersionMS), LOWORD(info->dwFileVersionMS),
                               HIWORD(info->dwFileVersionLS), LOWORD(info->dwFileVersionLS));
        }

        const IMAGE_NT_HEADERS& HeaderOf(const void* module)
        {
            const auto* dos = static_cast<const IMAGE_DOS_HEADER*>(module);
            return *reinterpret_cast<const IMAGE_NT_HEADERS*>(static_cast<const std::byte*>(module) + dos->e_lfanew);
        }

        // The linker writes the time into every file. Some programs write something else there, so it has to be a likely one.
        std::optional<std::tm> BuildTime(const void* module)
        {
            constexpr std::time_t kEarliest = 1'000'000'000; // the year 2001
            const std::time_t time = HeaderOf(module).FileHeader.TimeDateStamp;
            std::tm day{};
            const bool isKnown = time >= kEarliest && time <= std::time(nullptr) && gmtime_s(&day, &time) == 0;
            return isKnown ? std::optional(day) : std::nullopt;
        }

        std::string DayOf(const std::tm& time)
        {
            return std::format("{}-{:02}-{:02}", time.tm_year + 1900, time.tm_mon + 1, time.tm_mday);
        }

        LoadedFile Describe(HMODULE module, const std::wstring& path, std::wstring_view name, bool isInGame)
        {
            const std::optional<std::tm> time = BuildTime(module);
            return {
                .name = log::ToUtf8(std::filesystem::path(name)),
                .version = VersionOf(path),
                .made = time ? DayOf(*time) : "",
                .address = reinterpret_cast<std::uintptr_t>(module),
                .size = HeaderOf(module).OptionalHeader.SizeOfImage,
                .isInGame = isInGame,
            };
        }
    }

    std::vector<LoadedFile> FindLoadedFiles(std::unordered_set<std::uintptr_t>& known)
    {
        std::vector<HMODULE> modules(1024);
        DWORD needed = 0;
        if (!K32EnumProcessModules(GetCurrentProcess(), modules.data(),
                                   static_cast<DWORD>(modules.size() * sizeof(HMODULE)), &needed))
        {
            return {};
        }
        modules.resize(std::min<std::size_t>(modules.size(), needed / sizeof(HMODULE)));

        std::wstring windows(MAX_PATH, L'\0');
        windows.resize(GetSystemWindowsDirectoryW(windows.data(), static_cast<UINT>(windows.size())));
        const std::wstring game = ProgramDirectory().wstring();

        std::vector<LoadedFile> files;
        for (const HMODULE module : modules)
        {
            if (!known.insert(reinterpret_cast<std::uintptr_t>(module)).second)
            {
                continue;
            }
            const std::wstring path = PathOf(module);
            if (path.empty() || module == GetModuleHandleW(nullptr) || After(windows, path))
            {
                continue;
            }
            const std::optional<std::wstring_view> inGame = After(game, path);
            // The whole path of a file from elsewhere can contain the name of the player.
            const std::wstring_view name =
                inGame ? *inGame : std::wstring_view(path).substr(path.find_last_of(L'\\') + 1);
            files.push_back(Describe(module, path, name, inGame.has_value()));
        }
        std::ranges::sort(files, {}, [](const LoadedFile& file) { return std::tuple(!file.isInGame, file.name); });
        return files;
    }

    std::string BuildTimeOf(const void* address)
    {
        MEMORY_BASIC_INFORMATION region{};
        if (VirtualQuery(address, &region, sizeof(region)) == 0 || region.Type != MEM_IMAGE)
        {
            return {};
        }
        const std::optional<std::tm> time = BuildTime(region.AllocationBase);
        return time ? std::format("{} {:02}:{:02} UTC", DayOf(*time), time->tm_hour, time->tm_min) : "";
    }
}
