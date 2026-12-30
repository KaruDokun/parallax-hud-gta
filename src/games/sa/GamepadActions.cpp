#include "games/sa/GamepadActions.h"

#include <plugin.h>
#include <CControllerConfigManager.h>

#include <array>
#include <cstddef>

#include "core/Module.h"
#include "games/sa/MenuKeys.h"

namespace parallax::sa::gamepad_actions
{
    namespace
    {
        using gamepad::Button;

        constexpr int kActionCount = 59;

        // As on the PlayStation 2, whose controls GInput brings back. plugin-sdk names two of the actions differently:
        // PED_ANSWER_PHONE is the action key, SNEAK_ABOUT is walking.
        Button Original(int action)
        {
            switch (action)
            {
            case GO_FORWARD:
            case GO_BACK:
            case GO_LEFT:
            case GO_RIGHT:
            case SNEAK_ABOUT:
            case VEHICLE_STEERLEFT:
            case VEHICLE_STEERRIGHT:
            case VEHICLE_STEERUP:
            case VEHICLE_STEERDOWN:
                return Button::LeftStick;
            case VEHICLE_TURRETLEFT:
            case VEHICLE_TURRETRIGHT:
            case VEHICLE_TURRETUP:
            case VEHICLE_TURRETDOWN:
            case VEHICLE_MOUSELOOK:
                return Button::RightStick;
            case PED_SPRINT:
            case PED_SNIPER_ZOOM_OUT:
            case VEHICLE_ACCELERATE:
                return Button::A;
            case PED_FIREWEAPON:
            case VEHICLE_FIREWEAPON:
                return Button::B;
            case PED_JUMPING:
            case PED_SNIPER_ZOOM_IN:
            case VEHICLE_BRAKE:
                return Button::X;
            case VEHICLE_ENTER_EXIT:
                return Button::Y;
            case PED_ANSWER_PHONE:
            case PED_FIREWEAPON_ALT:
            case VEHICLE_FIREWEAPON_ALT:
                return Button::LB;
            case PED_LOCK_TARGET:
            case VEHICLE_HANDBRAKE:
                return Button::RB;
            case PED_CYCLE_WEAPON_LEFT:
            case VEHICLE_LOOKLEFT:
                return Button::LT;
            case PED_CYCLE_WEAPON_RIGHT:
            case VEHICLE_LOOKRIGHT:
                return Button::RT;
            case PED_DUCK:
            case VEHICLE_HORN:
                return Button::LS;
            case PED_LOOKBEHIND:
            case TOGGLE_SUBMISSIONS:
                return Button::RS;
            case CAMERA_CHANGE_VIEW_ALL_SITUATIONS:
                return Button::Back;
            case GROUP_CONTROL_FWD:
            case VEHICLE_RADIO_STATION_UP:
                return Button::Up;
            case GROUP_CONTROL_BWD:
            case VEHICLE_RADIO_STATION_DOWN:
                return Button::Down;
            case CONVERSATION_NO:
                return Button::Left;
            case CONVERSATION_YES:
                return Button::Right;
            default:
                return Button::None;
            }
        }

        // The game itself gives the actions to numbered buttons of a joystick, and Windows numbers the buttons of these
        // two kinds in a known order.
        Button Numbered(int number, menu_keys::Kind kind)
        {
            constexpr std::array kXbox{Button::A,    Button::B,     Button::X,  Button::Y,  Button::LB,
                                       Button::RB,   Button::Back,  Button::Start, Button::LS, Button::RS};
            constexpr std::array kSony{Button::X,  Button::A,  Button::B,    Button::Y,     Button::LB, Button::RB,
                                       Button::LT, Button::RT, Button::Back, Button::Start, Button::LS, Button::RS};
            const auto pick = [number](const auto& order)
            {
                const auto index = static_cast<std::size_t>(number - 1);
                return index < order.size() ? order[index] : Button::None;
            };
            if (number >= 13 && number <= 16) // the D-pad, which the game counts as buttons too
            {
                constexpr std::array kHat{Button::Up, Button::Right, Button::Down, Button::Left};
                return kHat[static_cast<std::size_t>(number - 13)];
            }
            switch (kind)
            {
            case menu_keys::Kind::XInput:
                return pick(kXbox);
            case menu_keys::Kind::Sony:
                return pick(kSony);
            default:
                return Button::None;
            }
        }
    }

    Button ButtonOf(int action)
    {
        // Without GInput the game reads the joystick by its own table.
        const menu_keys::Kind kind = menu_keys::GamepadKind();
        if ((kind == menu_keys::Kind::XInput || kind == menu_keys::Kind::Sony) && action >= 0 && action < kActionCount)
        {
            const unsigned int number = ControlsManager.m_actions[action].keys[CONTROLLER_PAD].keyCode;
            if (number != 0)
            {
                return Numbered(static_cast<int>(number), kind);
            }
        }
        return Original(action);
    }
}
