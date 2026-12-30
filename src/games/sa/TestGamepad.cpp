#include "games/sa/TestGamepad.h"

// For the VK_ codes.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <array>

#include "core/Input.h"
#include "core/Log.h"

namespace parallax::sa::test_gamepad
{
    namespace
    {
        using gamepad::Button;

        struct Pair
        {
            int key;
            Button button;
        };
        constexpr std::array kButtons{
            Pair{VK_UP, Button::Up},      Pair{VK_DOWN, Button::Down},  Pair{VK_LEFT, Button::Left}, Pair{VK_RIGHT, Button::Right},
            Pair{VK_RETURN, Button::A},   Pair{VK_BACK, Button::B},     Pair{VK_ESCAPE, Button::B},  Pair{VK_DELETE, Button::X},
            Pair{'R', Button::Y},         Pair{'Q', Button::LB},        Pair{'E', Button::RB},       Pair{'1', Button::LT},
            Pair{'2', Button::RT},        Pair{'F', Button::LS},        Pair{'H', Button::RS},       Pair{'P', Button::Start},
            Pair{VK_TAB, Button::Back},
        };

        // Whether the key is down. From now on nobody else sees it in this frame.
        bool Take(int key)
        {
            const bool isDown = input::IsDown(key);
            input::Hide(key);
            return isDown;
        }

        float Axis(int positive, int negative)
        {
            const float up = Take(positive) ? 1.0f : 0.0f;
            return up - (Take(negative) ? 1.0f : 0.0f);
        }
    }

    std::optional<gamepad::Reading> Read()
    {
        static bool isOn = false;
        if (input::Pressed(VK_F4))
        {
            isOn = !isOn;
            log::Info("Test gamepad: {}", isOn ? "on" : "off");
        }
        if (!isOn)
        {
            return std::nullopt;
        }

        gamepad::Reading reading;
        for (const Pair& pair : kButtons)
        {
            const bool isDown = Take(pair.key);
            reading[pair.button] = reading[pair.button] || isDown;
        }
        reading.leftX = Axis('D', 'A');
        reading.leftY = Axis('W', 'S');
        reading.rightX = Axis('L', 'J');
        reading.rightY = Axis('I', 'K');
        return reading;
    }
}
