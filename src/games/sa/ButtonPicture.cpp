#include "games/sa/ButtonPicture.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string_view>

#include "core/render/Color.h"
#include "core/render/Font.h"
#include "games/sa/Fonts.h"

namespace parallax::sa::button_picture
{
    namespace
    {
        using gamepad::Button;
        using menu_keys::Style;
        using render::Color;
        using render::Painter;
        using render::Rect;
        using render::Vec2;

        constexpr Color kFace = render::colors::kWhite;
        constexpr Color kInk = Color::FromHex(0x16201A);

        // Every button is laid out in a square of 40 units, the shoulder buttons in a box that is a little wider.
        constexpr float kGrid = 40.0f;
        constexpr float kShoulderWidth = 48.0f;
        constexpr float kRing = 2.6f;

        constexpr float kPi = std::numbers::pi_v<float>;

        std::string_view NameOf(Button button, Style style)
        {
            const bool playStation = style == Style::PlayStation;
            switch (button)
            {
            case Button::A:
                return "A";
            case Button::B:
                return "B";
            case Button::X:
                return "X";
            case Button::Y:
                return "Y";
            case Button::LB:
                return playStation ? "L1" : "LB";
            case Button::RB:
                return playStation ? "R1" : "RB";
            case Button::LT:
                return playStation ? "L2" : "LT";
            case Button::RT:
                return playStation ? "R2" : "RT";
            case Button::LS:
                return playStation ? "L3" : "LS";
            case Button::RS:
                return playStation ? "R3" : "RS";
            case Button::LeftStick:
                return "L";
            case Button::RightStick:
                return "R";
            case Button::Back:
                return playStation ? "SELECT" : "BACK";
            case Button::Start:
                return "START";
            default:
                return {};
            }
        }

        // Turns places on the grid into places on the canvas.
        struct Pen
        {
            Painter& painter;
            Vec2 corner;
            float scale;
            float opacity;

            Vec2 At(float x, float y) const
            {
                return {corner.x + x * scale, corner.y + y * scale};
            }

            Rect Box(float left, float top, float right, float bottom) const
            {
                return {corner.x + left * scale, corner.y + top * scale, corner.x + right * scale, corner.y + bottom * scale};
            }

            void Disc(Vec2 center, float radius, Color color) const
            {
                painter.FillRoundedRect(Box(center.x - radius, center.y - radius, center.x + radius, center.y + radius),
                                        radius * scale, color.Faded(opacity));
            }

            void Line(Vec2 from, Vec2 to, float width, Color color) const
            {
                const float length = std::hypot(to.x - from.x, to.y - from.y);
                const float x = (to.y - from.y) / length * width * 0.5f;
                const float y = (from.x - to.x) / length * width * 0.5f;
                const std::array<Vec2, 4> corners{At(from.x + x, from.y + y), At(to.x + x, to.y + y), At(to.x - x, to.y - y),
                                                  At(from.x - x, from.y - y)};
                painter.FillPolygon(corners, color.Faded(opacity));
            }

            void Name(const Rect& box, std::string_view name, float size) const
            {
                painter.DrawStringInRect(box, name, {fonts::HeadingBold(), size * scale, kInk.Faded(opacity), 0.0f});
            }
        };

        constexpr Vec2 kMiddle{kGrid * 0.5f, kGrid * 0.5f};

        void DrawDisc(const Pen& pen)
        {
            constexpr float kRadius = 19.3f;
            pen.Disc(kMiddle, kRadius, kInk);
            pen.Disc(kMiddle, kRadius - kRing, kFace);
        }

        // Cross, Circle, Square and Triangle.
        void DrawSymbol(const Pen& pen, Button button)
        {
            constexpr float kWidth = 3.6f;
            switch (button)
            {
            case Button::A:
                pen.Line({12.4f, 12.4f}, {27.6f, 27.6f}, kWidth, kInk);
                pen.Line({27.6f, 12.4f}, {12.4f, 27.6f}, kWidth, kInk);
                break;
            case Button::B:
                pen.painter.StrokeArc(pen.At(kMiddle.x, kMiddle.y), 8.6f * pen.scale, kWidth * pen.scale, 0.0f, 2.0f * kPi,
                                      kInk.Faded(pen.opacity));
                break;
            case Button::X:
                pen.painter.FillRect(pen.Box(11.0f, 11.0f, 29.0f, 29.0f), kInk.Faded(pen.opacity));
                pen.painter.FillRect(pen.Box(14.6f, 14.6f, 25.4f, 25.4f), kFace.Faded(pen.opacity));
                break;
            case Button::Y:
            {
                // One triangle inside another, both around the same middle.
                const auto fill = [&](float reach, Color color)
                {
                    const float side = reach * std::numbers::sqrt3_v<float> * 0.5f;
                    constexpr float kCenterY = 21.4f;
                    const std::array<Vec2, 3> corners{pen.At(kMiddle.x, kCenterY - reach), pen.At(kMiddle.x + side, kCenterY + reach * 0.5f),
                                                      pen.At(kMiddle.x - side, kCenterY + reach * 0.5f)};
                    pen.painter.FillPolygon(corners, color.Faded(pen.opacity));
                };
                fill(12.6f, kInk);
                fill(5.8f, kFace);
                break;
            }
            default:
                break;
            }
        }

        // The bumpers are rounder below, the triggers above.
        void DrawShoulder(const Pen& pen, bool isTrigger, std::string_view name)
        {
            const auto fill = [&](float inset, Color color)
            {
                constexpr int kSteps = 6; // of one corner
                std::array<Vec2, 4 * kSteps> outline;
                const float left = 1.0f + inset;
                const float right = kShoulderWidth - 1.0f - inset;
                const float top = 4.0f + inset;
                const float bottom = kGrid - 4.0f - inset;
                const float above = (isTrigger ? 12.0f : 6.0f) - inset;
                const float below = (isTrigger ? 6.0f : 12.0f) - inset;
                struct Corner
                {
                    float x;
                    float y;
                    float radius;
                };
                const std::array<Corner, 4> corners{{{right - below, bottom - below, below},
                                                     {left + below, bottom - below, below},
                                                     {left + above, top + above, above},
                                                     {right - above, top + above, above}}};
                std::size_t point = 0;
                for (std::size_t i = 0; i < corners.size(); ++i)
                {
                    for (int step = 0; step < kSteps; ++step)
                    {
                        const float angle =
                            kPi * 0.5f * (static_cast<float>(i) + static_cast<float>(step) / static_cast<float>(kSteps - 1));
                        outline[point++] = pen.At(corners[i].x + corners[i].radius * std::cos(angle),
                                                  corners[i].y + corners[i].radius * std::sin(angle));
                    }
                }
                pen.painter.FillPolygon(outline, color.Faded(pen.opacity));
            };
            fill(0.0f, kInk);
            fill(kRing, kFace);
            pen.Name(pen.Box(0.0f, 0.0f, kShoulderWidth, kGrid), name, 23.0f);
        }

        void DrawStick(const Pen& pen, std::string_view name)
        {
            DrawDisc(pen);
            constexpr float kHalf = 0.56f; // of an arc, in radians
            for (const float middle : {-kPi * 0.5f, kPi * 0.5f})
            {
                pen.painter.StrokeArc(pen.At(kMiddle.x, kMiddle.y), 13.8f * pen.scale, 2.0f * pen.scale, middle - kHalf,
                                      middle + kHalf, kInk.Faded(pen.opacity));
            }
            pen.Name(pen.Box(0.0f, 0.0f, kGrid, kGrid), name, 21.0f);
        }

        // The whole D-pad is white. For one direction it is dark with this arm white.
        void DrawDPad(const Pen& pen, Button button)
        {
            const auto fill = [&](float inset, Color color)
            {
                const Color faded = color.Faded(pen.opacity);
                const float edge = 1.0f + inset;
                const float side = 12.7f + inset;
                pen.painter.FillRect(pen.Box(side, edge, kGrid - side, kGrid - edge), faded);
                pen.painter.FillRect(pen.Box(edge, side, side, kGrid - side), faded);
                pen.painter.FillRect(pen.Box(kGrid - side, side, kGrid - edge, kGrid - side), faded);
            };
            const bool whole = button == Button::DPad;
            fill(0.0f, whole ? kInk : kFace);
            fill(whole ? kRing : 2.2f, whole ? kFace : kInk);

            // An arm that ends in a point near the middle.
            constexpr std::array<Vec2, 5> kArm{{{15.6f, 4.0f}, {24.4f, 4.0f}, {24.4f, 13.0f}, {20.0f, 17.6f}, {15.6f, 13.0f}}};
            std::array<Vec2, 5> arm{};
            for (std::size_t i = 0; i < arm.size(); ++i)
            {
                const auto [x, y] = kArm[i];
                switch (button)
                {
                case Button::Up:
                    arm[i] = pen.At(x, y);
                    break;
                case Button::Down:
                    arm[i] = pen.At(x, kGrid - y);
                    break;
                case Button::Left:
                    arm[i] = pen.At(y, x);
                    break;
                case Button::Right:
                    arm[i] = pen.At(kGrid - y, x);
                    break;
                default:
                    return;
                }
            }
            pen.painter.FillPolygon(arm, kFace.Faded(pen.opacity));
        }

        // Back and Start: small, with their name on them.
        constexpr float kPlateTop = 5.0f;
        constexpr float kPlateSize = 20.0f;
        constexpr float kPlatePadding = 8.0f;

        void DrawPlate(const Pen& pen, float width, std::string_view name)
        {
            const Rect box = pen.Box(0.0f, kPlateTop, width, kGrid - kPlateTop);
            pen.painter.FillRoundedRect(box, 7.0f * pen.scale, kInk.Faded(pen.opacity));
            pen.painter.FillRoundedRect(box.Inset(2.2f * pen.scale), 5.0f * pen.scale, kFace.Faded(pen.opacity));
            pen.Name(box, name, kPlateSize);
        }
    }

    float Width(const Painter& painter, Button button, Style style, float height)
    {
        const float scale = height / kGrid;
        switch (button)
        {
        case Button::None:
            return 0.0f;
        case Button::LB:
        case Button::RB:
        case Button::LT:
        case Button::RT:
            return kShoulderWidth * scale;
        case Button::Back:
        case Button::Start:
            return painter.MeasureString(NameOf(button, style), {fonts::HeadingBold(), kPlateSize * scale, kInk, 0.0f}) +
                   kPlatePadding * 2.0f * scale;
        default:
            return height;
        }
    }

    void Draw(Painter& painter, Vec2 topLeft, Button button, Style style, float height, float opacity)
    {
        const Pen pen{painter, topLeft, height / kGrid, opacity};
        const std::string_view name = NameOf(button, style);
        switch (button)
        {
        case Button::A:
        case Button::B:
        case Button::X:
        case Button::Y:
            DrawDisc(pen);
            if (style == Style::PlayStation)
            {
                DrawSymbol(pen, button);
            }
            else
            {
                pen.Name(pen.Box(0.0f, 0.0f, kGrid, kGrid), name, 25.0f);
            }
            break;
        case Button::LB:
        case Button::RB:
        case Button::LT:
        case Button::RT:
            DrawShoulder(pen, button == Button::LT || button == Button::RT, name);
            break;
        case Button::LS:
        case Button::RS:
        case Button::LeftStick:
        case Button::RightStick:
            DrawStick(pen, name);
            break;
        case Button::Up:
        case Button::Down:
        case Button::Left:
        case Button::Right:
        case Button::DPad:
            DrawDPad(pen, button);
            break;
        case Button::Back:
        case Button::Start:
            DrawPlate(pen, Width(painter, button, style, height) / pen.scale, name);
            break;
        default:
            break;
        }
    }
}
