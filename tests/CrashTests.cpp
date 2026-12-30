#include "CrashTests.h"

#include "doctest/doctest.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/Crash.h"
#include "core/Guard.h"
#include "core/Log.h"
#include "core/Module.h"
#include "core/SafeFile.h"

namespace
{
    namespace fs = std::filesystem;

    constexpr const char* kLog = "ParallaxHUD.CrashTest.log";

    volatile int gDepth = 0;

    // Calls itself until the stack is full.
    int FillStack(int level)
    {
        volatile char room[4096];
        room[0] = static_cast<char>(level);
        gDepth = level;
        return gDepth < 0 ? 0 : FillStack(level + 1) + room[0];
    }

    void ReadNothing()
    {
        const volatile int* volatile nothing = nullptr; // so that the compiler can't know what comes
        gDepth = *nothing;
    }

    DWORD WINAPI ReadNothingInThread(void*)
    {
        ReadNothing();
        return 0;
    }

    // Another handler repairs an error, as some mods do.
    LONG CALLBACK EndQuietly(EXCEPTION_POINTERS*)
    {
        ExitProcess(7);
    }

    void Throw()
    {
        throw std::runtime_error("nobody catches this");
    }

    std::string ReadFile(const fs::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

    // Runs this program with --crash and returns its log.
    std::string LogOf(const std::string& kind)
    {
        std::wstring program(32'768, L'\0');
        program.resize(GetModuleFileNameW(nullptr, program.data(), static_cast<DWORD>(program.size())));
        std::wstring command = L"\"" + program + L"\" --crash " + std::wstring(kind.begin(), kind.end());
        STARTUPINFOW start{};
        start.cb = sizeof(start);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &process))
        {
            return "no program";
        }
        constexpr DWORD kLongestMs = 30'000;
        const bool hasEnded = WaitForSingleObject(process.hProcess, kLongestMs) == WAIT_OBJECT_0;
        if (!hasEnded)
        {
            TerminateProcess(process.hProcess, 1);
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return hasEnded ? ReadFile(parallax::ModuleDirectory() / kLog) : "it didn't end";
    }

    std::string Name()
    {
        std::wstring program(32'768, L'\0');
        program.resize(GetModuleFileNameW(nullptr, program.data(), static_cast<DWORD>(program.size())));
        return parallax::log::ToUtf8(fs::path(program).filename());
    }
}

int EndBadly(std::string_view kind)
{
    // No window about the crash: nobody would close it.
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    parallax::log::Open(kLog);
    parallax::crash::Install();
    parallax::crash::AddDescription([] { parallax::log::WriteSafely(parallax::log::Level::Crash, "The test was here"); });
    if (kind == "reading")
    {
        parallax::Guarded("reading nothing", &ReadNothing);
    }
    else if (kind == "stack")
    {
        return FillStack(0);
    }
    else if (kind == "exception")
    {
        [] () noexcept { Throw(); }();
    }
    else if (kind == "thread")
    {
        const HANDLE thread = CreateThread(nullptr, 0, &ReadNothingInThread, nullptr, 0, nullptr);
        WaitForSingleObject(thread, INFINITE);
    }
    else if (kind == "exit")
    {
        parallax::crash::OnProgramEnds(false);
    }
    else if (kind == "handled")
    {
        AddVectoredExceptionHandler(0, &EndQuietly);
        ReadNothing();
    }
    return 0;
}

TEST_CASE("a crash leaves a report in the log")
{
    const std::string place = " at " + Name() + " 0x";
    SUBCASE("reading at a wrong address")
    {
        const std::string log = LogOf("reading");
        INFO(log);
        CHECK(log.contains("[crash] CRASH: access violation (0xC0000005)" + place));
        CHECK(log.contains("reading 0x00000000, in the thread of the game"));
        CHECK(log.contains("ParallaxHUD was at work: reading nothing"));
        CHECK(log.contains("The test was here"));
        CHECK(log.contains("The way there"));
        CHECK(log.contains("    " + Name() + " 0x"));
        CHECK(parallax::log::EndingOf(log) == parallax::log::Ending::BrokeOff);
    }
    SUBCASE("a full stack")
    {
        const std::string log = LogOf("stack");
        INFO(log);
        CHECK(log.contains("CRASH: the stack is full (0xC00000FD)" + place));
        CHECK(log.contains("The way there"));
    }
    SUBCASE("an exception that nothing catches")
    {
        const std::string log = LogOf("exception");
        INFO(log);
        CHECK(log.contains("CRASH: an error in ParallaxHUD that nothing could catch"));
    }
    SUBCASE("in another thread")
    {
        const std::string log = LogOf("thread");
        INFO(log);
        CHECK(log.contains("in another thread than the game's"));
        CHECK(log.contains("ParallaxHUD wasn't at work"));
    }
    SUBCASE("the program ends by itself")
    {
        const std::string log = LogOf("exit");
        INFO(log);
        CHECK(log.contains("[warning] The program ends although the game hasn't closed"));
        CHECK(!log.contains("CRASH: "));
    }
    SUBCASE("an error that somebody handles isn't a crash")
    {
        const std::string log = LogOf("handled");
        INFO(log);
        CHECK(log.contains("[warning] Error in the game: access violation"));
        CHECK(!log.contains("CRASH: "));
    }
}

TEST_CASE("the log of a run that broke off is kept")
{
    LogOf("reading");
    const std::string next = LogOf("exit");
    CHECK(next.contains("The game broke off last time"));
    CHECK(ReadFile(parallax::ModuleDirectory() / "ParallaxHUD.CrashTest.crash.log").contains("CRASH: access violation"));
}

TEST_CASE("a log tells how the run has ended")
{
    using parallax::log::Ending;
    using parallax::log::EndingOf;
    CHECK(EndingOf("") == Ending::Unknown);
    CHECK(EndingOf("[12:00:00.000] [info] ParallaxHUD 0.2.3 (Release build)\n") == Ending::Unknown);
    const std::string opened = "[12:00:00.000] [info] Log opened on 2026-12-30\n";
    CHECK(EndingOf(opened) == Ending::BrokeOff);
    const std::string closed = opened + "[12:10:00.000] [info] The game closes, and the mod has freed its video memory\n";
    CHECK(EndingOf(closed) == Ending::Closed);
    // After that a mod can still crash.
    CHECK(EndingOf(closed + "[12:10:01.000] [crash] CRASH: access violation\n") == Ending::BrokeOff);
}

TEST_CASE("an error stops only the work that it is in")
{
    CHECK(parallax::CurrentWork() == nullptr);
    const bool isDone = parallax::Guarded("outside", []
    {
        CHECK_FALSE(parallax::Guarded("inside", []
        {
            CHECK(std::string(parallax::CurrentWork()) == "inside");
            throw std::bad_alloc();
        }));
        CHECK(std::string(parallax::CurrentWork()) == "outside");
    });
    CHECK(isDone);
    CHECK(parallax::CurrentWork() == nullptr);
    CHECK_FALSE(parallax::Guarded("odd", [] { throw 1; }));
}

TEST_CASE("a file is replaced as a whole")
{
    const fs::path path = fs::temp_directory_path() / "ParallaxHUD.SaveTest.txt";
    std::error_code error;
    fs::remove(path, error);
    CHECK(parallax::SaveFile(path, "first\r\n"));
    CHECK(ReadFile(path) == "first\r\n");
    CHECK(parallax::SaveFile(path, "second"));
    CHECK(ReadFile(path) == "second");
    CHECK_FALSE(fs::exists(path.wstring() + L".new"));
    CHECK_FALSE(parallax::SaveFile(fs::temp_directory_path() / "no such folder" / "file.txt", "text"));
    fs::remove(path, error);
}
