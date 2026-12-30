#include "games/sa/Fonts.h"

#include <plugin.h>

#include <array>
#include <memory>

#include "core/Module.h"
#include "games/sa/GameLoop.h"

namespace parallax::sa::fonts
{
    namespace
    {
        enum Slot
        {
            kText,
            kTextMedium,
            kTextBold,
            kHeading,
            kHeadingBold,
            kSlotCount,
        };

        // Paths below <ASI folder>/ParallaxHUD/fonts, in Slot order.
        constexpr std::array<const char*, kSlotCount> kFiles{
            "RethinkSans/RethinkSans-Regular.ttf",
            "RethinkSans/RethinkSans-Medium.ttf",
            "RethinkSans/RethinkSans-Bold.ttf",
            "SairaExtraCondensed/SairaExtraCondensed-SemiBold.ttf",
            "SairaExtraCondensed/SairaExtraCondensed-Bold.ttf",
        };

        // The Cyrillic fonts that stand in for them when the game's texts are Russian, in Slot order as well.
        constexpr std::array<const char*, kSlotCount> kCyrillicFiles{
            "WixMadeforText/WixMadeforText-Regular.ttf",
            "WixMadeforText/WixMadeforText-Medium.ttf",
            "WixMadeforText/WixMadeforText-Bold.ttf",
            "SofiaSansExtraCondensed/SofiaSansExtraCondensed-SemiBold.ttf",
            "SofiaSansExtraCondensed/SofiaSansExtraCondensed-Bold.ttf",
        };

        using Fonts = std::array<std::unique_ptr<render::Font>, kSlotCount>;

        // A function-local static, so it is constructed on first use rather than at an unspecified
        // point among the other globals.
        Fonts& Loaded()
        {
            static Fonts fonts;
            return fonts;
        }

        Fonts& LoadedCyrillic()
        {
            static Fonts fonts;
            return fonts;
        }

        const render::Font* Get(Slot slot)
        {
            return Loaded()[slot].get();
        }
    }

    void Install()
    {
        const std::filesystem::path folder = AssetDirectory() / "fonts";
        for (int slot = 0; slot < kSlotCount; ++slot)
        {
            Loaded()[slot] = render::Font::Load(folder / kFiles[slot]);
            LoadedCyrillic()[slot] = render::Font::Load(folder / kCyrillicFiles[slot]);
            if (Loaded()[slot])
            {
                Loaded()[slot]->SetStandIn(LoadedCyrillic()[slot].get());
            }
        }

        // Atlas textures belong to RenderWare and must be freed before it shuts down; the fonts
        // themselves live until the mod is unloaded.
        game_loop::BeforeExit("freeing the fonts", [] { ReleaseAtlases(); });
    }

    void ReleaseAtlases()
    {
        for (const Fonts* fonts : {&Loaded(), &LoadedCyrillic()})
        {
            for (const auto& font : *fonts)
            {
                if (font)
                {
                    font->ReleaseAtlases();
                }
            }
        }
    }

    const render::Font* Text()
    {
        return Get(kText);
    }

    const render::Font* TextMedium()
    {
        return Get(kTextMedium);
    }

    const render::Font* TextBold()
    {
        return Get(kTextBold);
    }

    const render::Font* Heading()
    {
        return Get(kHeading);
    }

    const render::Font* HeadingBold()
    {
        return Get(kHeadingBold);
    }
}
