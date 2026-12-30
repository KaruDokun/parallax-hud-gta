#include "games/sa/LoadingView.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

#include "core/render/Canvas.h"
#include "core/render/Color.h"
#include "games/sa/Fonts.h"
#include "games/sa/Widgets.h"

namespace parallax::sa::loading_view
{
    namespace
    {
        using render::Color;
        using render::Painter;
        using render::Rect;
        using widgets::kMargin;

        constexpr Color kWhite = render::colors::kWhite;
        constexpr Color kNote = Color::FromHex(0xD9F2B5);
        constexpr Color kShade = Color::FromHex(0x0A100C);

        void DrawShade(Painter& painter, float opacity)
        {
            const float width = painter.GetCanvas().Width();
            const float height = painter.GetCanvas().Height();
            const Color light = kShade.WithAlpha(26).Faded(opacity);
            const Color dark = kShade.WithAlpha(230).Faded(opacity);
            const float begin = height * 0.3f;
            const float end = height * 0.86f;
            painter.FillRect({0.0f, 0.0f, width, begin}, light);
            painter.FillVerticalGradient({0.0f, begin, width, end}, light, dark);
            painter.FillRect({0.0f, end, width, height}, dark);
        }

        // From the bottom of the screen upwards: the text, the title, the place.
        void DrawTexts(Painter& painter, const View& view)
        {
            constexpr float kFromBottom = 110.0f;
            constexpr float kMostTextWidth = 1240.0f;
            constexpr float kLineHeight = 42.0f;
            constexpr float kLineTop = 11.0f; // from the top of a line to the top of its capital letters
            constexpr float kTitleHeight = 110.0f; // with the gap below
            constexpr float kTitleTop = 16.0f;
            constexpr float kPlaceHeight = 40.0f;
            constexpr float kPlaceTop = 8.0f;
            constexpr float kSpinnerRoom = 120.0f;

            const render::Canvas& canvas = painter.GetCanvas();
            const float width = canvas.Width() - kMargin * 2.0f - kSpinnerRoom;
            const render::TextStyle textStyle{fonts::Text(), 29.0f, kWhite.Faded(view.opacity), 0.0f};
            const std::vector<std::string> lines =
                widgets::BreakLines(painter, std::min(width, kMostTextWidth), view.text, textStyle);

            float y = canvas.Height() - kFromBottom - kLineHeight * static_cast<float>(lines.size());
            for (std::size_t i = 0; i < lines.size(); ++i)
            {
                painter.DrawString({kMargin, y + kLineHeight * static_cast<float>(i) + kLineTop}, lines[i], textStyle);
            }
            y -= kTitleHeight;
            const render::TextStyle titleStyle{fonts::HeadingBold(), 92.0f, kWhite.Faded(view.opacity), 0.01f};
            painter.DrawString({kMargin, y + kTitleTop}, view.title, widgets::Fitting(painter, view.title, titleStyle, width));
            painter.DrawString({kMargin, y - kPlaceHeight + kPlaceTop}, view.place,
                               {fonts::Heading(), 34.0f, kNote.Faded(view.opacity), 0.03f});
        }

        // A quarter of a ring that goes round once a second. It says that the game hasn't stopped, even while the line stands.
        void DrawSpinner(Painter& painter, const View& view)
        {
            constexpr float kRadius = 22.0f;
            constexpr float kThickness = 6.0f;
            constexpr float kFromBottom = 138.0f;
            constexpr float kTurn = std::numbers::pi_v<float> * 2.0f;
            const render::Canvas& canvas = painter.GetCanvas();
            const render::Vec2 center{canvas.Width() - kMargin - kRadius - kThickness, canvas.Height() - kFromBottom};
            painter.StrokeArc(center, kRadius, kThickness, 0.0f, kTurn, kWhite.WithAlpha(76).Faded(view.opacity));
            const float angle = (view.seconds - std::floor(view.seconds)) * kTurn;
            painter.StrokeArc(center, kRadius, kThickness, angle, angle + kTurn * 0.25f, kWhite.Faded(view.opacity));
        }
    }

    void Draw(Painter& painter, const View& view)
    {
        DrawShade(painter, view.opacity);
        DrawTexts(painter, view);
        DrawSpinner(painter, view);
        DrawLine(painter, view.share, view.opacity);
    }

    void DrawLine(Painter& painter, float share, float opacity)
    {
        constexpr float kHeight = 10.0f;
        const render::Canvas& canvas = painter.GetCanvas();
        const Rect line{0.0f, canvas.Height() - kHeight, canvas.Width(), canvas.Height()};
        painter.FillRect(line, kWhite.WithAlpha(46).Faded(opacity));
        painter.FillRect({line.left, line.top, line.right * std::clamp(share, 0.0f, 1.0f), line.bottom},
                         widgets::kGold.Faded(opacity));
    }
}
