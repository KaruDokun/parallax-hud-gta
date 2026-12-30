#include "games/sa/map/MapControls.h"

// <d3d9.h> brings in <windows.h>, whose min and max macros would break std::min and std::max.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <plugin.h>
#include <CAudioEngine.h>
#include <CMenuManager.h>
#include <eAudioEvents.h>
#include <extensions/Screen.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

#include "core/Gamepad.h"
#include "core/Input.h"
#include "core/render/Canvas.h"
#include "games/sa/MenuKeys.h"
#include "games/sa/ModSettings.h"
#include "games/sa/Tabs.h"
#include "games/sa/map/GameInfo.h"
#include "games/sa/map/MapState.h"
#include "games/sa/map/MapTools.h"
#include "games/sa/map/MapView.h"

namespace parallax::sa::map_screen
{
    namespace
    {
        using gamepad::Button;

        // Per second, while a key is held.
        constexpr float kZoomSpeed = 1.6f;
        constexpr float kMoveSpeed = 0.7f; // parts of the camera's distance
        constexpr float kTurnSpeed = 1.4f; // radians
        // One notch of the mouse wheel.
        constexpr float kZoomPerNotch = 0.18f;
        // How far the mouse turns the map, in radians for one unit of the canvas.
        constexpr float kTurnPerUnit = 0.004f;
        // The mouse has to move so far, in units of the canvas, before a press becomes a drag.
        constexpr float kDragThreshold = 6.0f;

        // 1, -1 or 0: which of two directions is held down.
        float Direction(bool forward, bool backward)
        {
            return (forward ? 1.0f : 0.0f) - (backward ? 1.0f : 0.0f);
        }

        void PlaySound(eAudioEvents sound)
        {
            AudioEngine.ReportFrontendAudioEvent(sound, 0.0f, 1.0f);
        }

        void Zoom(State& state, float amount)
        {
            state.motion.Zoom(amount, Cursor(state), Aspect(), state.scene->heights);
        }

        // `right` and `up` go from -1 to 1.
        void Move(State& state, float right, float up)
        {
            const float step = state.motion.Target().distance * kMoveSpeed * state.frameSeconds;
            state.motion.Pan(right * step, up * step);
        }

        void Turn(State& state, float part)
        {
            state.motion.Turn(part * kTurnSpeed * state.frameSeconds);
        }

        void ToggleFlatView(State& state)
        {
            if (!state.scene->isFlat)
            {
                state.motion.SetFlat(!state.motion.IsFlat());
            }
        }

        void ToggleTerritories(State& state)
        {
            if (state.overlay.HasTerritories())
            {
                const bool show = !mod_settings::MapTerritories();
                mod_settings::SetMapTerritories(show);
                state.overlay.ShowTerritories(show);
            }
        }

        // Goes to the player, no farther away than when the map opens.
        void CenterOnPlayer(State& state)
        {
            state.mousePoints = false;
            if (!game_info::MarksHidden())
            {
                const game_info::Player player = game_info::FindPlayer();
                state.motion.FlyTo(player.x, player.y, std::min(state.motion.Target().distance, kOpeningDistance));
            }
        }

        // Sets the waypoint at the mark or the place under the ring, or removes the one that the ring is on.
        void ToggleWaypoint(State& state)
        {
            if (game_info::MarksHidden())
            {
                return;
            }
            if (state.onWaypoint)
            {
                game_info::RemoveWaypoint();
                PlaySound(AE_FRONTEND_BACK);
                return;
            }
            game_info::Place place;
            if (const std::optional<MapMarks::Target> target = state.marks.Pointed())
            {
                place = {target->blip->x, target->blip->y};
            }
            else
            {
                const map::Vector ground = PlaceUnderCursor(state);
                const float edge = map::kEdge - 1.0f;
                place = {std::clamp(ground.x, -edge, edge), std::clamp(ground.y, -edge, edge)};
            }
            PlaySound(game_info::SetWaypoint(place) ? AE_FRONTEND_SELECT : AE_FRONTEND_ERROR);
        }

        // --- The index ------------------------------------------------------------------------------

        // Flies to the place that is highlighted now.
        void FollowIndex(State& state)
        {
            constexpr float kPlaceDistance = 1100.0f;
            if (const blips::Blip* place = state.index.Place())
            {
                state.motion.FlyTo(place->x, place->y, std::min(state.motion.Target().distance, kPlaceDistance));
            }
        }

        void ActOnIndex(State& state, bool acted, eAudioEvents sound)
        {
            if (acted)
            {
                PlaySound(sound);
                FollowIndex(state);
            }
        }

        // Goes into the highlighted list, or sets the waypoint at the highlighted place.
        void EnterIndex(State& state)
        {
            if (state.index.Enter())
            {
                ActOnIndex(state, true, AE_FRONTEND_SELECT);
            }
            else if (state.index.Place())
            {
                ToggleWaypoint(state);
            }
        }

        void HandleIndexKeys(State& state)
        {
            if (input::Pressed(VK_TAB) && !input::IsDown(VK_MENU)) // Alt+Tab means another window
            {
                const bool opened = state.index.Open();
                if (!opened)
                {
                    state.index.Close();
                }
                ActOnIndex(state, true, opened ? AE_FRONTEND_SELECT : AE_FRONTEND_BACK);
                state.mousePoints = false;
            }
            if (!state.index.IsOpen())
            {
                return;
            }
            const int step = (input::PressedOrRepeated(VK_DOWN) ? 1 : 0) - (input::PressedOrRepeated(VK_UP) ? 1 : 0);
            const bool enter = input::Pressed(VK_RETURN) || input::Pressed(VK_RIGHT);
            const bool back = input::Pressed(VK_LEFT);
            if (step != 0 || enter || back)
            {
                state.mousePoints = false;
            }
            ActOnIndex(state, step != 0 && state.index.Move(step), AE_FRONTEND_HIGHLIGHT);
            if (enter)
            {
                EnterIndex(state);
            }
            ActOnIndex(state, back && state.index.Back(), AE_FRONTEND_BACK);
        }

        void HandleIndexPad(State& state)
        {
            const bool right = gamepad::Pressed(Button::Right);
            const bool left = gamepad::Pressed(Button::Left);
            const bool choose = gamepad::Pressed(Button::A);
            const int step = (gamepad::PressedOrRepeated(Button::Down) ? 1 : 0) - (gamepad::PressedOrRepeated(Button::Up) ? 1 : 0);
            if (right || left || choose || step != 0)
            {
                state.mousePoints = false;
            }
            if (!state.index.IsOpen())
            {
                ActOnIndex(state, right && state.index.Open(), AE_FRONTEND_SELECT);
                return;
            }
            ActOnIndex(state, step != 0 && state.index.Move(step), AE_FRONTEND_HIGHLIGHT);
            if (right || choose)
            {
                EnterIndex(state);
            }
            ActOnIndex(state, left && state.index.Back(), AE_FRONTEND_BACK);
        }

        // A click counts when the button goes down: nothing in the index can be dragged.
        void HandleIndexMouse(State& state, float notches)
        {
            // The list moves by whole rows. Parts of a notch add up until there is one.
            state.scrolled = notches * state.scrolled < 0.0f ? notches : state.scrolled + notches;
            if (const int rows = static_cast<int>(state.scrolled); rows != 0)
            {
                state.index.Scroll(rows);
                state.scrolled -= static_cast<float>(rows);
            }
            if (!input::Pressed(VK_LBUTTON))
            {
                return;
            }
            switch (state.index.ClickAt(MouseOnCanvas(state)))
            {
            case MapIndex::Click::Nothing:
                break;
            case MapIndex::Click::Changed:
                ActOnIndex(state, true, AE_FRONTEND_SELECT);
                break;
            case MapIndex::Click::Chosen:
                ToggleWaypoint(state);
                break;
            }
        }

        // --- The map --------------------------------------------------------------------------------

        void HandleKeyboard(State& state)
        {
            constexpr std::array kMoveKeys{static_cast<int>('W'), static_cast<int>('A'), static_cast<int>('S'),
                                           static_cast<int>('D'), VK_UP, VK_LEFT, VK_DOWN, VK_RIGHT};
            if (std::ranges::any_of(kMoveKeys, [](int key) { return input::Pressed(key); }))
            {
                state.mousePoints = false;
            }
            const bool arrows = !state.index.IsOpen(); // or they belong to its lists
            const auto held = [arrows](int letter, int arrow)
            { return input::IsDown(letter) || (arrows && input::IsDown(arrow)); };
            Move(state, Direction(held('D', VK_RIGHT), held('A', VK_LEFT)), Direction(held('W', VK_UP), held('S', VK_DOWN)));
            Turn(state, Direction(input::IsDown('X'), input::IsDown('Z')));

            const float away =
                Direction(input::IsDown(VK_SUBTRACT) || input::IsDown(VK_OEM_MINUS) || input::IsDown(VK_NEXT),
                          input::IsDown(VK_ADD) || input::IsDown(VK_OEM_PLUS) || input::IsDown(VK_PRIOR));
            Zoom(state, away * kZoomSpeed * state.frameSeconds);

            if (input::Pressed('T'))
            {
                ToggleFlatView(state);
            }
            if (input::Pressed('G'))
            {
                ToggleTerritories(state);
            }
            if (input::Pressed('C'))
            {
                CenterOnPlayer(state);
            }
            if (input::Pressed(VK_RETURN) && !state.index.IsOpen())
            {
                ToggleWaypoint(state);
            }
        }

        // The left button drags the map or, with a click, sets the waypoint. The right one turns the map, the wheel
        // zooms.
        void HandleMouse(State& state)
        {
            // The game window reports the mouse here, in pixels, while a menu is open.
            const int x = std::clamp(FrontEndMenuManager.m_nMouseTempPosX, 0, static_cast<int>(SCREEN_WIDTH));
            const int y = std::clamp(FrontEndMenuManager.m_nMouseTempPosY, 0, static_cast<int>(SCREEN_HEIGHT));
            const int movedX = x - state.mouseX;
            const bool moved = movedX != 0 || y != state.mouseY;
            state.mouseX = x;
            state.mouseY = y;
            const float pixelsPerUnit = render::Canvas(SCREEN_WIDTH, SCREEN_HEIGHT).Scale();

            if (moved || input::Pressed(VK_LBUTTON))
            {
                state.mousePoints = true;
                menu_keys::UseKeyboard();
            }
            const float notches = -input::Wheel(); // towards the player zooms out and scrolls down
#if defined(DEBUG)
            map_tools::CountWheel(notches, state.motion.Target().distance, state.frameSeconds);
#endif
            state.index.Point(state.mousePoints ? std::optional(MouseOnCanvas(state)) : std::nullopt);
            if (!state.press && MouseOnIndex(state))
            {
                HandleIndexMouse(state, notches);
                return;
            }
            if (!state.press && MouseOnBar(state))
            {
                return; // the tabs belong to the pause menu
            }
            if (input::Pressed(VK_LBUTTON))
            {
                state.press = Press{x, y, std::nullopt};
            }
            if (state.press)
            {
                Press& press = *state.press;
                const float distance = std::hypot(static_cast<float>(x - press.x), static_cast<float>(y - press.y));
                if (!press.held && distance > kDragThreshold * pixelsPerUnit)
                {
                    press.held = PlaceUnderCursor(state);
                }
                if (press.held)
                {
                    state.motion.Drag(*press.held, Cursor(state), state.frameSeconds, Aspect(), state.scene->heights);
                }
                if (!input::IsDown(VK_LBUTTON))
                {
                    if (press.held)
                    {
                        state.motion.Release();
                    }
                    // Losing the window's focus also ends the press, but it isn't a click.
                    else if (input::Released(VK_LBUTTON))
                    {
                        ToggleWaypoint(state);
                    }
                    state.press.reset();
                }
            }

            if (input::IsDown(VK_RBUTTON))
            {
                state.motion.Turn(static_cast<float>(movedX) / pixelsPerUnit * kTurnPerUnit);
            }

            Zoom(state, notches * kZoomPerNotch);
        }

        // The left stick moves the map, the right one turns and zooms it, and the triggers zoom too. The buttons are
        // the same as in GTA 6: pressing the left stick goes to the player, pressing the right one switches between
        // 2D and 3D, X sets the waypoint. Y hides the territories of the gangs.
        void HandleGamepad(State& state)
        {
            if (gamepad::LeftX() != 0.0f || gamepad::LeftY() != 0.0f)
            {
                state.mousePoints = false;
                Move(state, gamepad::LeftX(), gamepad::LeftY());
            }
            Turn(state, gamepad::RightX());
            const float away = -gamepad::RightY() + Direction(gamepad::IsDown(Button::LT), gamepad::IsDown(Button::RT));
            Zoom(state, std::clamp(away, -1.0f, 1.0f) * kZoomSpeed * state.frameSeconds);

            if (gamepad::Pressed(Button::LS))
            {
                CenterOnPlayer(state);
            }
            if (gamepad::Pressed(Button::RS))
            {
                ToggleFlatView(state);
            }
            if (gamepad::Pressed(Button::Y))
            {
                ToggleTerritories(state);
            }
            if (gamepad::Pressed(Button::X))
            {
                ToggleWaypoint(state);
            }
        }
    }

    float Aspect()
    {
        return SCREEN_WIDTH / SCREEN_HEIGHT;
    }

    render::Vec2 MouseOnCanvas(const State& state)
    {
        const float scale = render::Canvas(SCREEN_WIDTH, SCREEN_HEIGHT).Scale();
        return {static_cast<float>(state.mouseX) / scale, static_cast<float>(state.mouseY) / scale};
    }

    bool MouseOnIndex(const State& state)
    {
        return state.mousePoints && state.index.Covers(MouseOnCanvas(state));
    }

    bool MouseOnBar(const State& state)
    {
        return state.mousePoints && !state.index.IsOpen() && MouseOnCanvas(state).y < tabs::kBarHeight;
    }

    map::ScreenPoint Cursor(const State& state)
    {
        if (!state.mousePoints || MouseOnIndex(state) || MouseOnBar(state))
        {
            return {};
        }
        return {static_cast<float>(state.mouseX) / SCREEN_WIDTH * 2.0f - 1.0f,
                1.0f - static_cast<float>(state.mouseY) / SCREEN_HEIGHT * 2.0f};
    }

    map::Vector PlaceUnderCursor(const State& state)
    {
        const map::Heights& heights = state.scene->heights;
        const map::Camera camera = map::MakeCamera(state.motion.Current(), state.motion.Ground(), Aspect(), heights);
        return map::PickGround(camera, Cursor(state), heights.surface);
    }

    void HandleControls(State& state)
    {
        HandleMouse(state);
        HandleIndexKeys(state);
        HandleIndexPad(state);
        HandleKeyboard(state);
        HandleGamepad(state);
    }

    bool LeaveList(State& state)
    {
        if (!state.index.Back())
        {
            return false;
        }
        state.mousePoints = false;
        FollowIndex(state);
        return true;
    }
}
