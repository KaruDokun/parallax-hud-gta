#include "games/sa/map/MapBaking.h"

#include <plugin.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <exception>
#include <fstream>
#include <memory>
#include <mutex>
#include <new>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <utility>

#include "core/Guard.h"
#include "core/Log.h"
#include "core/Module.h"
#include "core/bake/Progress.h"
#include "core/bake/Workers.h"
#include "core/map/SceneFormat.h"
#include "games/sa/GameLoop.h"
#include "games/sa/Multiplayer.h"
#include "games/sa/bake/Baker.h"
#include "games/sa/bake/FlatMap.h"

namespace parallax::sa::map_baking
{
    namespace
    {
        namespace fs = std::filesystem;

        struct State
        {
            std::thread thread;
            std::atomic<bool> stop = false;
            std::atomic<bool> isRunning = false;
            std::atomic<bool> isReady = false;
            std::atomic<Failure> failure = Failure::None;
            bake::Progress progress;
            std::atomic<bool> isReadingFlat = false;
            std::mutex flatMutex;
            std::unique_ptr<map::FlatPicture> flat;
        };

        State& Current()
        {
            // Never destroyed: if the game ends without a word, its threads are gone before the mod is.
            static State& state = *new State;
            return state;
        }

        fs::path Target()
        {
            return AssetDirectory() / "map-scene.bin";
        }

        bool IsUpToDate(const fs::path& path, std::uint64_t source)
        {
            std::ifstream file(path, std::ios::binary);
            map::FileHeader header{};
            return file.read(reinterpret_cast<char*>(&header), sizeof(header)) &&
                   std::memcmp(header.magic, map::kSceneMagic, sizeof(header.magic)) == 0 &&
                   header.version == map::kSceneVersion && header.source == source;
        }

        // Whether the game can spare the memory. It has 32 bits, so it can use two to four gigabytes, whatever the
        // computer has.
        bool HasRoom()
        {
            constexpr DWORDLONG kNeeded = 850; // MB: the work itself takes up to 600, and the game goes on beside it
            MEMORYSTATUSEX memory{};
            memory.dwLength = sizeof(memory);
            if (!GlobalMemoryStatusEx(&memory))
            {
                return true;
            }
            const DWORDLONG free = std::min(memory.ullAvailVirtual, memory.ullAvailPageFile) >> 20;
            log::Info("Map: the game has {} of its {} MB of memory left", free, memory.ullTotalVirtual >> 20);
            if (free < kNeeded)
            {
                log::Warning("Map: the flat map stays for now, because making the 3D map needs {} MB", kNeeded);
            }
            return free >= kNeeded;
        }

        // Counts in a small file how often the work has begun without an end. If it takes the game down with it, that must
        // not happen at every start. After an update of the mod or the game's files it may try again.
        class Attempts
        {
        public:
            Attempts(fs::path path, std::uint64_t source) : path_(std::move(path)), source_(source)
            {
                std::uint64_t counted = 0;
                int count = 0;
                if (std::ifstream(path_) >> counted >> count && counted == source)
                {
                    count_ = count;
                }
            }

            bool AreTooMany() const
            {
                // SA-MP ends the game without a word, so there it may also have been the player who left.
                const int most = multiplayer::IsActive() ? 10 : 3;
                return count_ >= most;
            }

            void Begin() const
            {
                std::ofstream(path_) << source_ << ' ' << count_ + 1;
            }

            void End() const
            {
                std::error_code error;
                fs::remove(path_, error);
            }

        private:
            fs::path path_;
            std::uint64_t source_;
            int count_ = 0;
        };

        void Bake(State& state, const fs::path& game, const fs::path& target, std::uint64_t source)
        {
            const Attempts attempts(target.parent_path() / "map-scene.attempts", source);
            if (attempts.AreTooMany())
            {
                log::Error("Map: the flat map stays, because making the 3D map ended the game several times. Delete "
                           "map-scene.attempts beside the mod's files to try again");
                state.failure = Failure::TooOften;
                return;
            }
            if (!HasRoom())
            {
                state.failure = Failure::Memory;
                return;
            }

            const bake::Workers workers(bake::Workers::SensibleCount(), &state.stop);
            log::Info("Map: making the 3D map from the files in {}, with {} threads", log::ToUtf8(game), workers.Count());
            fs::path unfinished = target;
            unfinished += ".part";
            std::error_code error;
            attempts.Begin();
            state.isRunning = true;
            try
            {
                {
                    std::ofstream file(unfinished, std::ios::binary | std::ios::trunc);
                    if (!file)
                    {
                        throw std::runtime_error("no file can be written into " + log::ToUtf8(target.parent_path()));
                    }
                    baker::BakeMap(game, workers, state.progress, file);
                }
                // The map finds either the whole file or none.
                fs::rename(unfinished, target);
                state.isReady = true;
                log::Info("Map: the 3D map is ready");
            }
            catch (const bake::Stopped&)
            {
                log::Info("Map: the game ends before the 3D map is ready. The next start begins again");
            }
            catch (const std::bad_alloc&)
            {
                log::Error("Map: the flat map stays, because the memory of the game is full");
                state.failure = Failure::Memory;
            }
            catch (const std::exception& reason)
            {
                log::Error("Map: the flat map stays, because the 3D map can't be made: {}", reason.what());
                state.failure = Failure::Other;
            }
            state.isRunning = false;
            fs::remove(unfinished, error);
            attempts.End();
        }

        // The game needs a moment to give its radar away, so the map screen has it long before the player gets there.
        void ReadFlatMap(State& state, const fs::path& game)
        {
            const auto started = std::chrono::steady_clock::now();
            try
            {
                auto flat = std::make_unique<map::FlatPicture>(baker::ReadFlatMap(game));
                const std::lock_guard lock(state.flatMutex);
                state.flat = std::move(flat);
                log::Info("Map: the flat map took {} ms", std::chrono::duration_cast<std::chrono::milliseconds>(
                                                              std::chrono::steady_clock::now() - started).count());
            }
            catch (const std::exception& reason)
            {
                log::Warning("Map: the stock map opens until the 3D map is ready. {}", reason.what());
            }
        }

        void Run(State& state)
        {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
            try
            {
                const fs::path game = ProgramDirectory();
                const fs::path target = Target();
                const std::uint64_t source = baker::SourceOf(game);
                if (IsUpToDate(target, source))
                {
                    state.isReady = true;
                    state.isReadingFlat = false;
                    return;
                }
                ReadFlatMap(state, game);
                state.isReadingFlat = false;
                Bake(state, game, target, source);
            }
            catch (const std::exception& reason)
            {
                log::Error("Map: there is no 3D map: {}", reason.what());
                state.failure = Failure::Other;
            }
            state.isReadingFlat = false;
        }

        void Stop()
        {
            State& state = Current();
            state.stop = true;
            if (state.thread.joinable())
            {
                state.thread.join();
            }
        }
    }

    void Install()
    {
        // The game has loaded its world by the first frame, so both don't read the disk at the same time.
        game_loop::AfterFrame("starting to make the map", []
        {
            static bool isStarted = false;
            if (isStarted)
            {
                return;
            }
            isStarted = true;
            State& state = Current();
            try
            {
                state.isReadingFlat = true;
                state.thread = std::thread([&state] { Guarded("making the 3D map", [&state] { Run(state); }); });
            }
            catch (const std::system_error& reason)
            {
                log::Error("Map: the stock map stays, because no thread can be started: {}", reason.what());
                state.isReadingFlat = false;
                state.failure = Failure::Other;
            }
        });
        game_loop::BeforeExit("stopping to make the map", [] { Stop(); });
    }

    std::optional<fs::path> SceneFile()
    {
        return Current().isReady ? std::optional(Target()) : std::nullopt;
    }

    std::optional<float> Progress()
    {
        const State& state = Current();
        return state.isRunning ? std::optional(state.progress.Now()) : std::nullopt;
    }

    std::unique_ptr<map::FlatPicture> TakeFlatMap()
    {
        State& state = Current();
        constexpr auto kLongest = std::chrono::seconds(3);
        const auto end = std::chrono::steady_clock::now() + kLongest;
        while (state.isReadingFlat && std::chrono::steady_clock::now() < end)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        const std::lock_guard lock(state.flatMutex);
        return std::move(state.flat);
    }

    Failure WhyNot()
    {
        return Current().failure;
    }
}
