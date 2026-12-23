"""Makes the fonts of the text tests. The build does not run this script, because the fonts are in the repo.

    python make_test_fonts.py

It needs the package fonttools. Each font has only a few simple shapes, thus a test can calculate their size.
"""

import pathlib

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.t2CharStringPen import T2CharStringPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import newTable
from fontTools.ttLib.tables._k_e_r_n import KernTable_format_0

FOLDER = pathlib.Path(__file__).parent


def draw(pen, points):
    if points:
        pen.moveTo(points[0])
        for point in points[1:]:
            pen.lineTo(point)
        pen.closePath()
    return pen


def box(left, bottom, right, top):
    return [(left, bottom), (left, top), (right, top), (right, bottom)]


def make_font(file, style, weight, glyphs, kerning=None):
    """glyphs: name -> (character or None, advance, points)"""
    names = list(glyphs)
    true_type = file.endswith(".ttf")
    builder = FontBuilder(1000, isTTF=true_type)
    builder.setupGlyphOrder(names)
    builder.setupCharacterMap({glyphs[n][0]: n for n in names if glyphs[n][0] is not None})
    if true_type:
        builder.setupGlyf({n: draw(TTGlyphPen(None), glyphs[n][2]).glyph() for n in names})
    else:
        strings = {n: draw(T2CharStringPen(glyphs[n][1], None), glyphs[n][2]).getCharString() for n in names}
        builder.setupCFF("EmpennageTest", {}, strings, {})
    left_sides = {n: min((x for x, _ in glyphs[n][2]), default=0) for n in names}
    builder.setupHorizontalMetrics({n: (glyphs[n][1], left_sides[n]) for n in names})
    builder.setupHorizontalHeader(ascent=800, descent=-200)
    builder.setupNameTable({"familyName": "Empennage Test", "styleName": style})
    builder.setupOS2(usWeightClass=weight, sTypoAscender=800, sTypoDescender=-200, sCapHeight=700, sxHeight=500)
    builder.setupPost()
    if kerning:
        table = KernTable_format_0()
        table.coverage, table.format, table.apple = 1, 0, False
        table.kernTable = kerning
        builder.font["kern"] = newTable("kern")
        builder.font["kern"].version = 0
        builder.font["kern"].kernTables = [table]
    builder.font["head"].created = builder.font["head"].modified = 0
    builder.font.recalcTimestamp = False
    builder.save(FOLDER / file)


missing = (None, 600, [])
space = (0x20, 300, [])
make_font("blocks-regular.ttf", "Regular", 400, {
    ".notdef": missing,
    "space": space,
    "A": (0x41, 800, box(100, 0, 700, 700)),
    "B": (0x42, 800, [(100, 0), (400, 700), (700, 0)]),
}, kerning={("A", "B"): -200})
make_font("blocks-bold.ttf", "Bold", 700, {
    ".notdef": missing,
    "space": space,
    "A": (0x41, 1000, box(50, 0, 950, 700)),
})
make_font("symbols.otf", "Regular", 400, {
    ".notdef": missing,
    "middle": (0x4E2D, 1000, [(100, 300), (500, 700), (900, 300), (500, -100)]),
})
