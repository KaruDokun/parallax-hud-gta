#include "doctest/doctest.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <format>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "GameFiles.h"
#include "SceneReader.h"
#include "core/bake/Progress.h"
#include "core/bake/Workers.h"
#include "core/files/Bytes.h"
#include "games/sa/bake/Baker.h"
#include "games/sa/bake/SurfaceNames.h"

using namespace parallax;
using namespace parallax::sa::baker;

namespace
{
    // What a test can add to the tiny game.
    struct Extras
    {
        bool hollow = false;  // a part of the land lies lower than the sea
        bool bridge = false;  // the street crosses a pit over something that looks like a house
        bool railway = false; // with a long straight part
    };

    // An island in the sea, with a street across it, a house, a mast and a tree.
    class TinyGame
    {
    public:
        explicit TinyGame(const Extras& extras = {})
        {
            test::Shape island;
            island.textures = {"grasstype4", "sandnew_law"};
            constexpr int kCells = 24;
            constexpr float kSize = 20.0f;
            constexpr int kStreetStart = 4;
            const auto corner = [&extras](int x, int y)
            {
                const float px = (static_cast<float>(x) - kCells / 2.0f) * kSize;
                const float py = (static_cast<float>(y) - kCells / 2.0f) * kSize;
                const float fromEdge = static_cast<float>(kCells) * kSize / 2.0f - std::max(std::fabs(px), std::fabs(py));
                if (extras.hollow && px >= kHollow.x - 60.0f && px <= kHollow.x + 60.0f && py >= kHollow.y - 60.0f &&
                    py <= kHollow.y + 60.0f)
                {
                    return Vec3{px, py, kHollow.z};
                }
                if (extras.bridge && std::fabs(px) <= kHalfBridge && py >= -40.0f && py <= 60.0f)
                {
                    return Vec3{px, py, kHeight - 7.0f};
                }
                return Vec3{px, py, std::min(kHeight, fromEdge * 0.25f - 6.0f)};
            };
            for (int y = 0; y < kCells; ++y)
            {
                for (int x = 0; x < kCells; ++x)
                {
                    const bool isStreet = y == kCells / 2 && x >= kStreetStart && x < kCells - kStreetStart;
                    const bool isPit = extras.bridge && std::fabs(corner(x, y).x + kSize / 2.0f) < kHalfBridge;
                    if (isStreet && !isPit)
                    {
                        continue;
                    }
                    const bool isBeach = corner(x, y).z < 3.0f || corner(x + 1, y + 1).z < 3.0f;
                    island.AddQuad(corner(x, y), corner(x + 1, y), corner(x + 1, y + 1), corner(x, y + 1), isBeach ? 1 : 0);
                }
            }
            test::Shape street;
            street.textures = {"vegasroad1_256"};
            const float gap = extras.bridge ? kHalfBridge : 0.0f;
            street.AddQuad({-160, 0, kHeight}, {-gap, 0, kHeight}, {-gap, 20, kHeight}, {-160, 20, kHeight}, 0);
            street.AddQuad({gap, 0, kHeight}, {160, 0, kHeight}, {160, 20, kHeight}, {gap, 20, kHeight}, 0);
            test::Shape bridge;
            bridge.textures = {"brickwall", "dirtyroof"};
            bridge.AddBox({-kHalfBridge, 0, kHeight - 2.0f}, {kHalfBridge, 20, kHeight}, 0);
            test::Shape house;
            house.textures = {"brickwall", "dirtyroof"};
            house.AddBox({-12, -9, 0}, {12, 9, 14}, 0);
            test::Shape mast;
            mast.textures = {"radiomast"};
            mast.mask = "radiomasta";
            mast.AddQuad({-2, 0, 0}, {2, 0, 0}, {2, 0, 40}, {-2, 0, 40}, 0);
            test::Shape tree;
            tree.textures = {"leaves"};
            tree.AddBox({-3, -3, 3}, {3, 3, 9}, 0);

            std::vector<Vec3> nodes;
            for (int i = 0; i <= 7; ++i)
            {
                nodes.push_back({-145.0f + 41.0f * static_cast<float>(i), 10.0f, kHeight});
            }
            // All of them have to lie in one square of the path files, so the whole island lies a little to the side.
            for (Vec3& node : nodes)
            {
                node = node + kPlace;
            }
            const std::uint16_t square = test::SquareOf(nodes[0]);
            folder_.Write("models/gta3.img",
                          test::MakeArchive({{"island.dff", test::MakeModel(island)},
                                             {"street.dff", test::MakeModel(street)},
                                             {"house.dff", test::MakeModel(house)},
                                             {"bridge.dff", test::MakeModel(bridge)},
                                             {"mast.dff", test::MakeModel(mast)},
                                             {"veg_tree.dff", test::MakeModel(tree)},
                                             {"tiny.txd", test::MakeTextures({{"grasstype4", 8, 0xFF40A040, false},
                                                                              {"sandnew_law", 8, 0xFFE0D090, false},
                                                                              {"vegasroad1_256", 8, 0xFF606060, false},
                                                                              {"brickwall", 8, 0xFFA05040, false},
                                                                              {"radiomast", 32, 0xFFA0A0A0, true},
                                                                              {"leaves", 8, 0xFF208020, true}})},
                                             {"nodes" + std::to_string(square) + ".dat", test::MakeRoads(square, {.roads = {nodes}})}}));
            folder_.Write("data/gta.dat", "IDE DATA\\MAPS\\tiny.IDE\nIPL DATA\\MAPS\\tiny.IPL\n");
            folder_.Write("data/maps/tiny.ide", "objs\n1, island, tiny, 299, 0\n2, street, tiny, 299, 0\n3, house, tiny, 299, 0\n"
                                                "4, mast, tiny, 299, 4\n5, veg_tree, tiny, 299, 4\n6, bridge, tiny, 299, 0\nend\n");
            folder_.Write("data/maps/tiny.ipl", "inst\n"
                                                "1, island, 0, 400, 400, 0, 0, 0, 0, 1, -1\n"
                                                "2, street, 0, 400, 400, 0, 0, 0, 0, 1, -1\n"
                                                "3, house, 0, 460, 440, 10, 0, 0, 0, 1, -1\n"
                                                "4, mast, 0, 340, 440, 10, 0, 0, 0, 1, -1\n"
                                                "5, veg_tree, 0, 340, 340, 10, 0, 0, 0, 1, -1\n" +
                                                    std::string(extras.bridge ? "6, bridge, 0, 400, 400, 0, 0, 0, 0, 1, -1\n" : "") +
                                                    "end\n");
            if (extras.railway)
            {
                folder_.Write("data/paths/tracks.dat", "6\n220 340 10 0\n240 340 10 0\n260 340 10 0\n"
                                                       "500 340 10 0\n520 340 10 0\n540 340 10 0\n");
            }
            // The sea lies under the whole island, but not under the hollow.
            const Vec3 hole = kPlace + kHollow;
            const float half = extras.hollow ? 70.0f : 0.0f;
            folder_.Write("data/water.dat", "processed\n" + Sea(-3000, -3000, hole.x - half, 3000) +
                                                Sea(hole.x + half, -3000, 3000, 3000) +
                                                Sea(hole.x - half, -3000, hole.x + half, hole.y - half) +
                                                Sea(hole.x - half, hole.y + half, hole.x + half, 3000));
        }

        static constexpr float kHeight = 10.0f;
        static constexpr Vec3 kPlace{400.0f, 400.0f, 0.0f};
        static constexpr Vec3 kHollow{100.0f, 120.0f, -0.4f}; // from the middle of the island
        static constexpr float kHalfBridge = 40.0f;

        const test::Folder& Folder() const
        {
            return folder_;
        }

        std::string Bake(int threads) const
        {
            const bake::Workers workers(threads);
            bake::Progress progress;
            std::ostringstream file;
            BakeMap(folder_.Path(), workers, progress, file);
            return file.str();
        }

    private:
        // A line of water.dat: a rectangle of the sea. An empty one is left out.
        static std::string Sea(float left, float bottom, float right, float top)
        {
            if (left >= right || bottom >= top)
            {
                return {};
            }
            const auto corner = [](float x, float y) { return std::format("{} {} 0 0 0 0 0 ", x, y); };
            return corner(left, bottom) + corner(right, bottom) + corner(left, top) + corner(right, top) + "1\n";
        }

        test::Folder folder_;
    };
}

TEST_CASE("the names of textures tell what a surface is")
{
    CHECK(SurfaceOf("vegasroad1_256") == Surface::Tarmac);
    CHECK(SurfaceOf("grasstype4") == Surface::Grass);
    CHECK(SurfaceOf("sandnew_law") == Surface::Sand);
    CHECK(SurfaceOf("ws_sandstone2") != Surface::Sand);
    CHECK(SurfaceOf("roadsign_vgn") == Surface::Nothing);
    CHECK(SurfaceOf("redclifftop256") == Surface::Rock);
    CHECK(SurfaceOf("whatever") == Surface::Wall);
    CHECK(IsPatternOfBars("goldengate5_sfw"));
    CHECK_FALSE(IsPatternOfBars("brickwall"));
}

TEST_CASE("a tiny game becomes a map")
{
    const TinyGame game;
    const std::string data = game.Bake(3);
    const test::Scene scene = test::ReadScene(data);
    CHECK(scene.header.source == SourceOf(game.Folder().Path()));

    using map::Detail;
    using map::Layer;
    for (const Detail detail : {Detail::Full, Detail::Simple, Detail::Far})
    {
        CHECK(scene.CountTriangles(detail, Layer::Ground) > 10);
        CHECK(scene.CountTriangles(detail, Layer::Buildings) >= 10);
    }
    CHECK(scene.CountTriangles(Detail::Simple, Layer::Sea) > 100);
    CHECK(scene.CountTriangles(Detail::Full, Layer::Roads) >= 2);
    CHECK(scene.CountTriangles(Detail::Full, Layer::Lines) > 4);
    CHECK(scene.CountTriangles(Detail::Far, Layer::FarRoads) >= 2);
    CHECK(scene.CountTriangles(Detail::Full, Layer::Decks) == 0);
    CHECK(scene.patterns.size() == 1);
    CHECK(scene.bars.size() == 1);

    // Heights: the grids lie around the middle of the map.
    const auto at = [](const auto& grid, float cell, float x, float y)
    {
        const float middle = static_cast<float>(grid.Width()) / 2.0f;
        return grid.At(static_cast<int>(x / cell + middle), static_cast<int>(y / cell + middle));
    };
    const Vec3& place = TinyGame::kPlace;
    const float height = at(scene.surface, scene.surfaceCell, place.x, place.y + 60.0f) * map::kSurfaceStep;
    CHECK(height == doctest::Approx(TinyGame::kHeight).epsilon(0.01));
    CHECK(at(scene.surface, scene.surfaceCell, -1000.0f, 0.0f) == 0);
    CHECK(at(scene.ground, scene.header.gridCell, place.x, place.y) > 5.0f);
    CHECK(at(scene.obstacles, scene.header.gridCell, 460.0f, 440.0f) == doctest::Approx(24.0f).epsilon(0.02));
    CHECK(at(scene.obstacles, scene.header.gridCell, -1000.0f, 0.0f) == 0.0f);

    // Cars go both ways along the one street.
    REQUIRE(scene.roads.size() == 1);
    CHECK(scene.junctions.size() == 2);
    CHECK(scene.roads[0].flags == (map::kForth | map::kBack | map::kDrawn));
    CHECK(scene.roads[0].length == doctest::Approx(287.0f).epsilon(0.03));

    // The number of threads must not change anything.
    CHECK(game.Bake(1) == data);
}

namespace
{
    // The highest place of a layer at a point, with all details. Nothing if the layer isn't there.
    std::optional<float> TopOf(const test::Scene& scene, map::Layer layer, float x, float y)
    {
        std::optional<float> top;
        for (const test::Tile& tile : scene.tiles)
        {
            for (const map::Part& part : tile.parts)
            {
                if (tile.header.detail != map::Detail::Full || part.layer != layer)
                {
                    continue;
                }
                for (std::uint32_t i = part.firstIndex; i < part.firstIndex + part.indexCount; i += 3)
                {
                    const auto corner = [&](std::uint32_t j) { return tile.vertices[part.firstVertex + tile.indices[i + j]]; };
                    const map::Vertex a = corner(0);
                    const map::Vertex b = corner(1);
                    const map::Vertex c = corner(2);
                    const auto area = [](float ax, float ay, float bx, float by, float cx, float cy)
                    { return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax); };
                    const float whole = area(a.x, a.y, b.x, b.y, c.x, c.y);
                    if (whole == 0.0f)
                    {
                        continue;
                    }
                    const float shareA = area(x, y, b.x, b.y, c.x, c.y) / whole;
                    const float shareB = area(a.x, a.y, x, y, c.x, c.y) / whole;
                    const float shareC = 1.0f - shareA - shareB;
                    if (shareA >= 0.0f && shareB >= 0.0f && shareC >= 0.0f)
                    {
                        top = std::max(top.value_or(-1000.0f), a.z * shareA + b.z * shareB + c.z * shareC);
                    }
                }
            }
        }
        return top;
    }
}

TEST_CASE("land that lies lower than the sea stays on top")
{
    const test::Scene scene = test::ReadScene(TinyGame(Extras{.hollow = true}).Bake(2));
    const Vec3 place = TinyGame::kPlace + TinyGame::kHollow;
    for (const float step : {-20.0f, 1.0f, 25.0f})
    {
        const std::optional<float> top = TopOf(scene, map::Layer::Ground, place.x + step, place.y + step / 2.0f);
        REQUIRE(top);
        CHECK(*top == doctest::Approx(TinyGame::kHollow.z).epsilon(0.05));
    }
}

TEST_CASE("a street goes on over a bridge that looks like a house")
{
    const test::Scene scene = test::ReadScene(TinyGame(Extras{.bridge = true}).Bake(2));
    for (const float x : {-60.0f, -25.0f, 1.0f, 25.0f, 60.0f})
    {
        const std::optional<float> top = TopOf(scene, map::Layer::Roads, TinyGame::kPlace.x + x, TinyGame::kPlace.y + 10.5f);
        REQUIRE(top);
        CHECK(*top == doctest::Approx(TinyGame::kHeight).epsilon(0.05));
    }
}

TEST_CASE("a railway has no gap where its points are far apart")
{
    const test::Scene scene = test::ReadScene(TinyGame(Extras{.railway = true}).Bake(2));
    for (const float x : {230.0f, 300.0f, 380.0f, 450.0f, 530.0f})
    {
        CHECK(TopOf(scene, map::Layer::Tracks, x, 340.3f));
    }
}

TEST_CASE("the map has to be made again when a file of the game changes")
{
    const TinyGame game;
    const std::uint64_t source = SourceOf(game.Folder().Path());
    CHECK(source == SourceOf(game.Folder().Path()));
    game.Folder().Write("data/maps/tiny.ipl", "inst\nend\n");
    CHECK(source != SourceOf(game.Folder().Path()));
}

TEST_CASE("a game without its files gives a reason and no map")
{
    const test::Folder folder;
    const bake::Workers workers(2);
    bake::Progress progress;
    std::ostringstream file;
    CHECK_THROWS_AS(BakeMap(folder.Path(), workers, progress, file), files::FileError);
}

TEST_CASE("baking stops when somebody asks for it")
{
    const TinyGame game;
    const std::atomic<bool> stop = true;
    const bake::Workers workers(2, &stop);
    bake::Progress progress;
    std::ostringstream file;
    CHECK_THROWS_AS(BakeMap(game.Folder().Path(), workers, progress, file), bake::Stopped);
}
