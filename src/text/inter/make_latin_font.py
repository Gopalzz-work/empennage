"""Makes InterLatin.ttf from InterVariable.ttf. docs/fonts.md describes when to run it.

    python -m pip install fonttools==4.69.1
    python src/text/inter/make_latin_font.py

The file has the same outlines, widths and kerning as InterVariable.ttf, for fewer characters. It does not have the axis for the
optical size, because Empennage always uses the default value of this axis. An equal version of fonttools makes an equal file.
"""

from pathlib import Path

from fontTools.subset import Options, Subsetter
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

FOLDER = Path(__file__).parent
CHARACTERS = [
    *range(0x0020, 0x0250),  # Latin, with the extensions A and B
    *range(0x02B0, 0x0370),  # accents
    *range(0x1E00, 0x1F00),  # more Latin letters, for example those of Vietnamese
    *range(0x1D2C, 0x1DC0),  # raised and lowered letters. The auto-hinter of FreeType measures them for characters such as U+00B2.
    *range(0x2000, 0x20A0),  # punctuation, raised and lowered digits
    *range(0x20A0, 0x20D0),  # currencies
    *range(0x2100, 0x2150),  # letter-like characters, for example the trademark sign
    *range(0x2190, 0x219A),  # arrows
    *(0x2212, 0x221A, 0x221E, 0x2248, 0x2260, 0x2264, 0x2265),  # mathematics
    0x2304,  # the arrow of a select
    0x2713,  # the mark of a checkbox and of a select
    0xFFFD,
]


def main():
    font = TTFont(FOLDER / "InterVariable.ttf", recalcTimestamp=False)
    options = Options()
    options.layout_features = ["kern"]  # Empennage uses no other feature.
    options.notdef_outline = True  # The rectangle for a missing character
    options.name_IDs = ["*"]  # The names have the copyright notice and the license.
    subsetter = Subsetter(options)
    subsetter.populate(unicodes=CHARACTERS)
    subsetter.subset(font)
    # instantiateVariableFont calculates the outlines of the other weights again and rounds them. The old values are exact.
    outlines = {
        glyph: [change for change in changes if "opsz" not in change.axes]
        for glyph, changes in font["gvar"].variations.items()
    }
    font = instantiateVariableFont(font, {"opsz": 14})
    font["gvar"].variations = outlines
    path = FOLDER / "InterLatin.ttf"
    font.save(path)
    print(f"{path.name}: {path.stat().st_size} bytes, {len(font.getBestCmap())} characters")


main()
