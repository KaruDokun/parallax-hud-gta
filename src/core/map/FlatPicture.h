// A picture of the whole map from above, for the time until its shapes are there: see MakeFlatScene in Scene.h.

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace parallax::map
{
    struct FlatPicture
    {
        // It covers the same square as the light: kLightSide in SceneFormat.h.
        static constexpr int kSide = 2048;

        // 5 bits of red, 6 of green and 5 of blue, to save memory. The first row is in the south.
        std::vector<std::uint16_t> pixels;
        std::uint32_t waterColor = 0; // 0xAARRGGBB, for the sea around the picture

        static constexpr std::uint16_t Pack(int red, int green, int blue)
        {
            return static_cast<std::uint16_t>((red >> 3) << 11 | (green >> 2) << 5 | blue >> 3);
        }

        // As the video card sees it.
        static constexpr std::uint32_t Unpack(std::uint16_t color)
        {
            const std::uint32_t red = color >> 11;
            const std::uint32_t green = color >> 5 & 63;
            const std::uint32_t blue = color & 31;
            return 0xFF000000 | (red << 3 | red >> 2) << 16 | (green << 2 | green >> 4) << 8 | (blue << 3 | blue >> 2);
        }
    };
}
