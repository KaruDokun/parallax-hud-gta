#include "core/Gamepad.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>

#include "core/Log.h"

namespace parallax::gamepad
{
    namespace
    {
        using Clock = std::chrono::steady_clock;

        // As for the keys: see Input.cpp.
        constexpr auto kRepeatDelay = std::chrono::milliseconds(400);
        constexpr auto kRepeatInterval = std::chrono::milliseconds(90);

        // A stick that nobody touches is never quite in its middle.
        constexpr float kDeadZone = 0.24f;
        // How far a stick has to go before it counts as a button. It counts as let go a little earlier, or it would
        // flicker at the edge.
        constexpr float kStickOn = 0.6f;
        constexpr float kStickOff = 0.45f;
        constexpr BYTE kTriggerOn = 60; // of 255

        // --- XInput -----------------------------------------------------------------------------------

        // From <xinput.h>. The mod asks for the library while it runs instead of linking to it: which of its versions is
        // there depends on Windows, and a game without a gamepad doesn't need any.
        struct XInputGamepad
        {
            WORD buttons;
            BYTE leftTrigger;
            BYTE rightTrigger;
            SHORT leftX;
            SHORT leftY;
            SHORT rightX;
            SHORT rightY;
        };
        struct XInputState
        {
            DWORD packet;
            XInputGamepad gamepad;
        };
        using XInputGetState = DWORD(WINAPI*)(DWORD user, XInputState* state);

        constexpr int kUserCount = 4;
        // Asking for a gamepad that isn't there takes a noticeable time, so only one of the places is asked at a time, and
        // rarely.
        constexpr auto kSearchInterval = std::chrono::milliseconds(1500);

        XInputGetState FindGetState()
        {
            for (const wchar_t* name : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"})
            {
                if (const HMODULE library = LoadLibraryW(name))
                {
                    if (const FARPROC function = GetProcAddress(library, "XInputGetState"))
                    {
                        return reinterpret_cast<XInputGetState>(reinterpret_cast<void*>(function));
                    }
                }
            }
            log::Info("Gamepad: Windows has no XInput");
            return nullptr;
        }

        // Takes away the rest around the middle, so that the movement still begins softly.
        void SetStick(SHORT rawX, SHORT rawY, float& x, float& y)
        {
            const float fullX = std::clamp(static_cast<float>(rawX) / 32767.0f, -1.0f, 1.0f);
            const float fullY = std::clamp(static_cast<float>(rawY) / 32767.0f, -1.0f, 1.0f);
            const float length = std::hypot(fullX, fullY);
            if (length <= kDeadZone)
            {
                x = y = 0.0f;
                return;
            }
            const float scale = std::min(1.0f, (length - kDeadZone) / (1.0f - kDeadZone)) / length;
            x = fullX * scale;
            y = fullY * scale;
        }

        Reading Translate(const XInputGamepad& state)
        {
            struct Bit
            {
                WORD mask;
                Button button;
            };
            constexpr std::array kBits{
                Bit{0x0001, Button::Up},   Bit{0x0002, Button::Down},  Bit{0x0004, Button::Left}, Bit{0x0008, Button::Right},
                Bit{0x0010, Button::Start}, Bit{0x0020, Button::Back}, Bit{0x0040, Button::LS},   Bit{0x0080, Button::RS},
                Bit{0x0100, Button::LB},   Bit{0x0200, Button::RB},    Bit{0x1000, Button::A},    Bit{0x2000, Button::B},
                Bit{0x4000, Button::X},    Bit{0x8000, Button::Y},
            };
            Reading reading;
            for (const Bit& bit : kBits)
            {
                reading[bit.button] = (state.buttons & bit.mask) != 0;
            }
            reading[Button::LT] = state.leftTrigger >= kTriggerOn;
            reading[Button::RT] = state.rightTrigger >= kTriggerOn;
            SetStick(state.leftX, state.leftY, reading.leftX, reading.leftY);
            SetStick(state.rightX, state.rightY, reading.rightX, reading.rightY);
            return reading;
        }

        // --- The snapshot -----------------------------------------------------------------------------

        struct State
        {
            Reading now;
            std::array<bool, kButtonCount> pressed{};
            std::array<bool, kButtonCount> repeated{};
            std::array<Clock::time_point, kButtonCount> nextRepeat{};
            bool connected = false;
        };

        // A function-local static, constructed on first use (see Log.cpp for why).
        State& Current()
        {
            static State state;
            return state;
        }

        std::size_t Index(Button button)
        {
            return static_cast<std::size_t>(button);
        }

        void PushStickButtons(Reading& reading, const Reading& before)
        {
            const auto push = [&](Button button, float along, float across)
            {
                const float needed = before.down[Index(button)] ? kStickOff : kStickOn;
                // Only the direction in which the stick goes farther, so that a slanted push isn't two.
                reading[button] = along > needed && along >= std::abs(across);
            };
            push(Button::StickUp, reading.leftY, reading.leftX);
            push(Button::StickDown, -reading.leftY, reading.leftX);
            push(Button::StickRight, reading.leftX, reading.leftY);
            push(Button::StickLeft, -reading.leftX, reading.leftY);
        }
    }

    std::optional<Reading> ReadXInput()
    {
        static const XInputGetState getState = FindGetState();
        static DWORD user = 0; // the one that is connected, or the next one to ask
        static bool connected = false;
        static int unasked = kUserCount; // at the beginning all of them are asked at once
        static Clock::time_point searchAt;
        if (!getState || (!connected && unasked == 0 && Clock::now() < searchAt))
        {
            return std::nullopt;
        }

        XInputState state{};
        do
        {
            if (getState(user, &state) == ERROR_SUCCESS)
            {
                if (!connected)
                {
                    connected = true;
                    log::Info("Gamepad: number {} found (XInput)", user + 1);
                }
                return Translate(state.gamepad);
            }
            if (connected)
            {
                connected = false;
                log::Info("Gamepad: number {} is gone", user + 1);
            }
            user = (user + 1) % kUserCount;
            unasked = std::max(0, unasked - 1);
        } while (unasked > 0);
        searchAt = Clock::now() + kSearchInterval;
        return std::nullopt;
    }

    void Update(const std::optional<Reading>& reading)
    {
        State& state = Current();
        Reading now = reading.value_or(Reading{});
        PushStickButtons(now, state.now);

        // What is held already when the gamepad appears or the game's window comes back isn't a new press.
        const bool isNew = reading.has_value() && !state.connected;
        const Clock::time_point time = Clock::now();
        for (std::size_t i = 0; i < kButtonCount; ++i)
        {
            const bool wasDown = state.now.down[i];
            state.pressed[i] = now.down[i] && !wasDown && !isNew;
            state.repeated[i] = false;
            if (now.down[i] && !wasDown)
            {
                state.nextRepeat[i] = time + kRepeatDelay;
            }
            else if (now.down[i] && time >= state.nextRepeat[i])
            {
                state.repeated[i] = true;
                state.nextRepeat[i] = time + kRepeatInterval;
            }
        }
        state.now = now;
        state.connected = reading.has_value();
    }

    bool IsDown(Button button)
    {
        return Current().now.down[Index(button)];
    }

    bool Pressed(Button button)
    {
        return Current().pressed[Index(button)];
    }

    bool PressedOrRepeated(Button button)
    {
        return Current().pressed[Index(button)] || Current().repeated[Index(button)];
    }

    bool IsTouched()
    {
        const Reading& now = Current().now;
        return std::ranges::any_of(now.down, [](bool down) { return down; }) || now.leftX != 0.0f || now.leftY != 0.0f ||
               now.rightX != 0.0f || now.rightY != 0.0f;
    }

    float LeftX()
    {
        return Current().now.leftX;
    }

    float LeftY()
    {
        return Current().now.leftY;
    }

    float RightX()
    {
        return Current().now.rightX;
    }

    float RightY()
    {
        return Current().now.rightY;
    }

    void Consume()
    {
        Current().pressed.fill(false);
        Current().repeated.fill(false);
    }
}
