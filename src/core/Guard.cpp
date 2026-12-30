#include "core/Guard.h"

#include <array>
#include <atomic>
#include <utility>

#include "core/Log.h"

namespace parallax
{
    namespace
    {
        constinit thread_local const char* tWork = nullptr;

        struct Failure
        {
            std::atomic<const char*> name = nullptr;
            std::atomic<int> count = 0;
        };
        constinit std::array<Failure, 32> gFailures{};
        constexpr int kMostReports = 3;
    }

    const char* CurrentWork()
    {
        return tWork;
    }

    namespace guard
    {
        Name::Name(const char* name)
            : before_(std::exchange(tWork, name))
        {
        }

        Name::~Name()
        {
            tWork = before_;
        }

        void Report(const char* name, const char* reason)
        {
            for (Failure& failure : gFailures)
            {
                const char* known = nullptr;
                if (!failure.name.compare_exchange_strong(known, name) && known != name)
                {
                    continue;
                }
                if (++failure.count > kMostReports)
                {
                    return;
                }
                break;
            }
            log::WriteSafely(log::Level::Error, "An error while %s: %s. The game goes on without it", name, reason);
        }
    }
}
