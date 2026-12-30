// The tabs of the pause menu, after GTA 6: CJ, Map, Brief and Stats behind one dark bar with the time and the money, and
// what the last two have in common: a list of sections on the left, and a long page on the right that scrolls.
//
// Which tab is open is in PauseMenu.cpp.

#pragma once

#include <optional>
#include <span>
#include <string_view>

#include "core/render/Geometry.h"
#include "core/render/Painter.h"
#include "games/sa/Localization.h"

namespace parallax::sa::tabs
{
    enum class Tab
    {
        Cj,
        Map,
        Brief,
        Stats,
    };
    inline constexpr int kTabCount = 4;

    // The next tab in this direction, 1 or -1; after the last one comes the first.
    Tab Neighbor(Tab tab, int direction);

    inline constexpr float kBarHeight = 100.0f;

    // The line under the open tab glides to it from the last one. On a server there is only the map, so the bar has just
    // its title then.
    void DrawBar(render::Painter& painter, Tab open, std::string_view time, std::string_view money, float opacity);

    // What the pages lie on: the green of the other screens, darker because there is text everywhere.
    void DrawBackground(render::Painter& painter);

    // The tab under this point of the canvas, on the bar as it was drawn last. The keys at its ends count as the
    // neighbors of the open tab.
    std::optional<Tab> At(render::Vec2 point);

    // --- The list on the left --------------------------------------------------------------------------------

    void DrawList(render::Painter& painter, std::span<const localization::Text> items, int selected);
    // The row under this point of the canvas; nothing if there is none.
    std::optional<int> ListRowAt(render::Vec2 point, int count);

    // --- The page on the right ------------------------------------------------------------------------------

    // Where the page is on the canvas. It leaves room for the prompts below.
    render::Rect PageArea(const render::Canvas& canvas);

    // A page that is longer than the screen. Nothing cuts off what is drawn, so every line asks how visible it is: it
    // fades out where the page ends.
    class Scroller
    {
    public:
        void ToTop();
        void ToEnd(); // where a page with the newest line below starts

        // Moves the page by notches of the mouse wheel.
        void Scroll(float notches);

        // The height of everything on the page and of the area for it. Call it before drawing in every frame.
        void Update(float content, float area);

        bool IsNeeded() const;

        // How far the page has gone up.
        float Offset() const
        {
            return shown_;
        }

        // From 0 to 1, for a line at this height within the area.
        float Visibility(float top, float bottom) const;

        // A thin bar at the right of the page. Nothing if everything fits.
        void DrawBar(render::Painter& painter, const render::Rect& area) const;

    private:
        float content_ = 0.0f;
        float area_ = 0.0f;
        float target_ = 0.0f;
        float shown_ = 0.0f;
        bool toEnd_ = false;
        bool jump_ = true; // without a movement: the page has just opened
    };
}
