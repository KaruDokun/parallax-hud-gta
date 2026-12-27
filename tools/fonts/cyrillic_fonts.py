"""Makes the Cyrillic fonts in assets/fonts from the variable fonts of Google Fonts.

The mod's own fonts have no Cyrillic letters, and stb_truetype can't read variable fonts, so every weight becomes
a file of its own, with only the characters that the mod draws (kRanges in src/core/render/Font.cpp).

    pip install fonttools
    python tools/fonts/cyrillic_fonts.py "WixMadeforText[wght].ttf" "SofiaSansExtraCondensed[wght].ttf"

The variable fonts: https://github.com/google/fonts/tree/main/ofl/wixmadefortext and .../ofl/sofiasansextracondensed
"""

import sys
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

ASSETS = Path(__file__).resolve().parents[2] / "assets" / "fonts"
CHARACTERS = [*range(0x20, 0x7F), *range(0xA0, 0x100), *range(0x400, 0x460), 0x490, 0x491, 0x2013, 0x2014, 0x2018,
              0x2019, 0x201C, 0x201D, 0x2022, 0x2026, *range(0x2190, 0x2194)]

# Each weight looks as heavy as the Latin font that it stands in for.
FONTS = {
    "WixMadeforText": {"Regular": 400, "Medium": 500, "Bold": 700},
    "SofiaSansExtraCondensed": {"SemiBold": 700, "Bold": 800},
}


def main(sources: list[str]) -> None:
    for (family, weights), source in zip(FONTS.items(), sources, strict=True):
        for name, weight in weights.items():
            font = instancer.instantiateVariableFont(TTFont(source), {"wght": weight})
            options = subset.Options(layout_features=["kern"], hinting=False, name_IDs=["*"], notdef_outline=True)
            subsetter = subset.Subsetter(options)
            subsetter.populate(unicodes=CHARACTERS)
            subsetter.subset(font)
            target = ASSETS / family / f"{family}-{name}.ttf"
            target.parent.mkdir(parents=True, exist_ok=True)
            font.save(target)
            print(target.name, target.stat().st_size)


if __name__ == "__main__":
    main(sys.argv[1:])
