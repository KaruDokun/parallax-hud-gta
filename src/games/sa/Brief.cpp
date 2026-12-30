#include "games/sa/Brief.h"

#include <plugin.h>
#include <safetyhook.hpp>
#include <CMessages.h>

#include <intrin.h> // _ReturnAddress

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "core/Guard.h"
#include "core/Log.h"
#include "games/sa/Hooks.h"
#include "games/sa/Multiplayer.h"

namespace parallax::sa::brief
{
    namespace
    {
        // CMessages::AddToPreviousBriefArray: the game calls it for every text that belongs into its own Brief.
        constexpr std::uintptr_t kAddToPreviousBriefs = 0x69DD50;
        // Where CHud::SetHelpMessage goes on after calling it. Nothing else tells help from the other texts.
        constexpr std::uintptr_t kAfterCallForHelp = 0x588D0B;

        constexpr std::size_t kMostMessages = 100;

        // Function-local statics, constructed on first use (see Log.cpp for why).
        std::deque<Message>& All()
        {
            static std::deque<Message> messages;
            return messages;
        }

        SafetyHookInline& AddHook()
        {
            static SafetyHookInline hook;
            return hook;
        }

        void Remember(Kind kind, std::string text)
        {
            if (text.empty())
            {
                return;
            }
            std::deque<Message>& messages = All();
            // The game repeats itself: the help at a shop comes with every visit. Once is enough, at its last place.
            std::erase_if(messages, [&](const Message& message) { return message.kind == kind && message.text == text; });
            messages.push_back({kind, std::move(text)});
            if (messages.size() > kMostMessages)
            {
                messages.pop_front();
            }
        }

        // Puts the numbers and the name into a text, as the game does when it shows it.
        std::string Complete(const char* text, const std::array<int, 6>& numbers, const char* name)
        {
            std::array<char, 800> filled{}; // the game has half of this for a message
            CMessages::InsertNumberInString(text, numbers[0], numbers[1], numbers[2], numbers[3], numbers[4], numbers[5],
                                            filled.data());
            if (name)
            {
                CMessages::InsertStringInString(filled.data(), name);
            }
            return filled.data();
        }

        void __cdecl AddToPreviousBriefs(const char* text, int n1, int n2, int n3, int n4, int n5, int n6, const char* name)
        {
            const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
            Guarded("remembering a message for the Brief tab", [&]
            {
                if (!text)
                {
                    return;
                }
                std::string message = Complete(text, {n1, n2, n3, n4, n5, n6}, name);
                const Kind kind = caller == kAfterCallForHelp     ? Kind::Help
                                  : message.starts_with("~z~") ? Kind::Dialogue
                                                                  : Kind::Objective;
                Remember(kind, std::move(message));
            });
            AddHook().ccall<void>(text, n1, n2, n3, n4, n5, n6, name);
        }
    }

    void Install()
    {
        if (multiplayer::IsActive())
        {
            return; // no missions there, and no Brief tab
        }
        if (!hooks::Create(AddHook(), kAddToPreviousBriefs, reinterpret_cast<void*>(&AddToPreviousBriefs),
                           "CMessages::AddToPreviousBriefArray"))
        {
            log::Error("Couldn't hook CMessages::AddToPreviousBriefArray: the Brief tab stays empty");
        }
        plugin::Events::reInitGameEvent.before += [] { All().clear(); };
    }

    const std::deque<Message>& Messages()
    {
        return All();
    }
}
