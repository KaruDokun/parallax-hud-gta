#include "games/sa/bake/FlatMap.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <vector>

#include "core/files/Archive.h"
#include "core/files/Bytes.h"
#include "core/files/Textures.h"
#include "core/map/SceneFormat.h"
#include "games/sa/bake/Palette.h"

namespace parallax::sa::baker
{
    namespace
    {
        using map::FlatPicture;

        // radar00.txd to radar143.txd: twelve rows of twelve pictures, from the north-west to the south-east.
        constexpr int kRows = 12;
        constexpr float kTileSide = 500.0f; // meters
        constexpr float kMapHalf = kRows * kTileSide * 0.5f;
        constexpr float kPixel = map::kLightSide / FlatPicture::kSide; // meters
        constexpr float kPictureHalf = map::kLightSide * 0.5f;

        // The game paints its radar with a few plain colors, and each of them has a counterpart on the 3D map. Streets are
        // black on the radar and houses white.
        struct Counterpart
        {
            Color radar;
            Color map;
        };
        constexpr Color kSea = palette::kMiddle;
        constexpr std::array kCounterparts{
            Counterpart{Hex(0x738AAD), kSea},
            Counterpart{Hex(0x000000), palette::kRoad},
            Counterpart{Hex(0xFFFFFF), Hex(0xAAB6D2)}, // houses
            Counterpart{Hex(0x9C9A9C), Hex(0xC8CAD5)}, // cities
            Counterpart{Hex(0x396929), Hex(0x8ABD93)}, // forest
            Counterpart{Hex(0x738A39), Hex(0xAACA9A)}, // grass
            Counterpart{Hex(0x9C8673), Hex(0xEAD4A6)}, // desert
            Counterpart{Hex(0x736552), Hex(0xD3BC94)}, // earth
            Counterpart{Hex(0xE7C36B), Hex(0xF7E7BB)}, // sand
            Counterpart{Hex(0x4A0000), palette::kRail},
        };

        Color Translate(const Color& radar)
        {
            constexpr float kReach = 14.0f;    // of 255
            constexpr float kEdgeReach = 9.0f; // less, because plain colors come first
            Color sum;
            float weights = 0.0f;
            const auto add = [&](const Color& from, const Color& to, float reach)
            {
                const float red = radar.red - from.red;
                const float green = radar.green - from.green;
                const float blue = radar.blue - from.blue;
                const float weight = std::exp(-(red * red + green * green + blue * blue) / (2.0f * reach * reach));
                sum = sum + to * weight;
                weights += weight;
            };
            for (const auto& [from, to] : kCounterparts)
            {
                add(from, to, kReach);
                // At the edge of a street its black is mixed with the color beside it.
                for (const float black : {0.35f, 0.65f})
                {
                    add(from * (1.0f - black), Mix(to, palette::kRoad, black), kEdgeReach);
                }
            }
            // A mod may have painted the radar anew. What has no counterpart stays as it is, only lighter.
            constexpr float kLeast = 0.001f;
            const Color own = Mix(radar, Hex(0xFFFFFF), 0.35f);
            return (sum + own * kLeast) * (1.0f / (weights + kLeast));
        }

        // Translate() for every color, in steps of eight.
        class Translation
        {
        public:
            Translation() : colors_(kSteps * kSteps * kSteps)
            {
                const auto value = [](std::size_t step) { return static_cast<float>(step) * 255.0f / (kSteps - 1); };
                for (std::size_t i = 0; i < colors_.size(); ++i)
                {
                    colors_[i] = Translate({value(i / (kSteps * kSteps)), value(i / kSteps % kSteps), value(i % kSteps)});
                }
            }

            const Color& Of(const Color& radar) const
            {
                const auto step = [](float value)
                { return std::min(static_cast<std::size_t>(value * (kSteps - 1) / 255.0f + 0.5f), kSteps - 1); };
                return colors_[(step(radar.red) * kSteps + step(radar.green)) * kSteps + step(radar.blue)];
            }

        private:
            static constexpr std::size_t kSteps = 32;
            std::vector<Color> colors_;
        };

        Color ColorAt(const files::ColorPicture& picture, int x, int y)
        {
            const int column = std::clamp(x, 0, static_cast<int>(picture.width) - 1);
            const int row = std::clamp(y, 0, static_cast<int>(picture.height) - 1);
            return Hex(picture.pixels[static_cast<std::size_t>(row) * picture.width + column]);
        }

        // Blends between the middles of the points. `x` and `y` go from 0 to 1, from the top left.
        Color Sample(const files::ColorPicture& picture, float x, float y)
        {
            const float column = x * static_cast<float>(picture.width) - 0.5f;
            const float row = y * static_cast<float>(picture.height) - 0.5f;
            const int left = static_cast<int>(std::floor(column));
            const int top = static_cast<int>(std::floor(row));
            const float right = column - static_cast<float>(left);
            return Mix(Mix(ColorAt(picture, left, top), ColorAt(picture, left + 1, top), right),
                       Mix(ColorAt(picture, left, top + 1), ColorAt(picture, left + 1, top + 1), right),
                       row - static_cast<float>(top));
        }

        // The pixels whose middles lie between two edges, in meters from the south or west edge of the picture.
        int FirstPixel(float edge)
        {
            return std::clamp(static_cast<int>(std::ceil(edge / kPixel - 0.5f)), 0, FlatPicture::kSide);
        }

        void DrawTile(FlatPicture& flat, const files::ColorPicture& tile, int row, int column, const Translation& translation)
        {
            const float west = static_cast<float>(column) * kTileSide - kMapHalf;
            const float north = kMapHalf - static_cast<float>(row) * kTileSide;
            const int left = FirstPixel(west + kPictureHalf);
            const int right = FirstPixel(west + kTileSide + kPictureHalf);
            const int bottom = FirstPixel(north - kTileSide + kPictureHalf);
            const int top = FirstPixel(north + kPictureHalf);
            const auto place = [](int pixel, float part) { return (static_cast<float>(pixel) + part) * kPixel - kPictureHalf; };
            for (int y = bottom; y < top; ++y)
            {
                for (int x = left; x < right; ++x)
                {
                    // Four samples keep narrow streets whole when a mod has brought larger pictures.
                    Color sum;
                    for (const float dy : {0.25f, 0.75f})
                    {
                        for (const float dx : {0.25f, 0.75f})
                        {
                            sum = sum + translation.Of(Sample(tile, (place(x, dx) - west) / kTileSide,
                                                              (north - place(y, dy)) / kTileSide));
                        }
                    }
                    const Color color = sum * 0.25f;
                    flat.pixels[static_cast<std::size_t>(y) * FlatPicture::kSide + x] =
                        FlatPicture::Pack(static_cast<int>(color.red + 0.5f), static_cast<int>(color.green + 0.5f),
                                          static_cast<int>(color.blue + 0.5f));
                }
            }
        }
    }

    map::FlatPicture ReadFlatMap(const std::filesystem::path& game)
    {
        const files::Archive archive(game / "models" / "gta3.img");
        const Translation translation;
        const std::uint16_t sea = FlatPicture::Pack(static_cast<int>(kSea.red), static_cast<int>(kSea.green),
                                                    static_cast<int>(kSea.blue));
        FlatPicture flat;
        flat.waterColor = FlatPicture::Unpack(sea);
        flat.pixels.assign(static_cast<std::size_t>(FlatPicture::kSide) * FlatPicture::kSide, sea);
        int found = 0;
        for (int i = 0; i < kRows * kRows; ++i)
        {
            const files::Archive::Entry* entry = archive.Find(std::format("radar{:02}.txd", i));
            if (!entry)
            {
                continue; // sea
            }
            const std::vector<std::byte> data = archive.Read(*entry);
            if (const std::optional<files::ColorPicture> tile = files::ReadColors(data))
            {
                DrawTile(flat, *tile, i / kRows, i % kRows, translation);
                ++found;
            }
        }
        if (found == 0)
        {
            throw files::FileError("the game has no pictures for its radar");
        }
        return flat;
    }
}
