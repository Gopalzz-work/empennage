# Fonts

Empennage draws text with FreeType. The font family Inter 4.1 is a part of the library, and an app can add its own font files. `empennage/font.h` is the public interface.

## The license of Inter

The code of Empennage has the MIT license, but Inter has the SIL Open Font License 1.1. Each app that contains Empennage also contains Inter. Thus an app must obey these rules:

- **Give the license to the user.** Each copy of the app must contain the copyright notice and the license text. Copy `src/text/inter/LICENSE.txt` into the folder of the app, or show the text in the app, for example in an "About" window.
- **Do not sell the font alone.** You can sell an app that contains it.
- **If you change the font file,** the new file must keep the same license.

The license applies only to the font. It does not change the license of your app or of your documents.

FreeType has its own license. It asks you to name the FreeType project in the documentation of your app.

## Add a font

```c
const emp_font_desc_t font = {.family = "Brand", .path = "fonts/Brand.ttf"};
if (emp_font_add(&font) != EMP_OK) {
    /* The log contains the reason. */
}
```

- The file is a TrueType or OpenType file (`.ttf`, `.otf`), or the first font of a collection (`.ttc`). It must have outlines and a table of Unicode characters. Compressed files (`.woff`, `.woff2`) are not supported.
- **Weights:** add one variable font, or one file for each weight with the same family name. If a weight does not exist, the text uses the closest one. The order is that of CSS. Empennage does not make a font bold itself. Of two files with the same weight, the app gets the last one.
- **Fallback:** a font with `.fallback = true` also supplies the characters that a different family does not have. The order is: the family of the text, the fallback fonts in the order of `emp_font_add`, Inter, and the default font of LVGL, which has the `LV_SYMBOL` characters. If no font has a character, the text shows a rectangle with the word "MISSING".
- **Damaged files:** `emp_font_add` compares the checksum of each table in the file, because FreeType accepts a font with damaged outlines. The one exception is the table `head`, because some good fonts have a wrong checksum there. A test with 796 fonts of Windows found no other difference.
- **Memory:** Empennage reads a file into memory one time and keeps it until `emp_stop`.

### Text that is visible already

An app can add a font while it runs. All fonts that exist then get the new file, and LVGL measures all text again before the next frame:

- A character that was missing appears.
- A text whose family was unknown changes from Inter to the new family. Its line height can still be that of Inter until the theme or the display scale changes. Thus add a font before a theme uses its family.
- Text can become wider or narrower, thus the layout can change.

## Limits

| Limit | Value | At the limit |
| --- | --- | --- |
| Font files of the app | 32 | `emp_font_add` returns `EMP_ERROR_LIMIT_REACHED` |
| Different fonts: family, weight and size | 1024 | The log has one warning, and new text uses the most similar font that exists |
| Text size | 1 to 1024 display pixels | `EMP_ERROR_INVALID_ARGUMENT` |
| Glyph images in the cache | 8192 images and 16 MB | The cache removes the image that was not used for the longest time |

**Fonts:** each display scale needs new sizes, and LVGL keeps pointers to fonts, thus Empennage cannot remove a font. An app with 6 sizes and 3 weights uses 18 fonts for each scale. It reaches the limit only after 56 different scales. Its text then stays visible, but the size can be a little wrong.

**Cache:** a window with 3840 x 2160 pixels has 8.3 million pixels, and glyph images have 1 byte for each pixel. Thus the images of two such windows full of text fit into the cache. In a steady frame, text makes no new glyph image. The test `text_steady_frame` proves it. The Vulkan renderer copies each image into the glyph texture, which `docs/renderers.md` describes.

## Decisions

### One variable font file

Inter supplies a variable font and static fonts with one weight for each file. Empennage uses the variable font without a change.

| | Variable font | Static fonts |
| --- | --- | --- |
| Size for the 9 weights of Tailwind | 0.88 MB | 3.7 MB |
| Weights | All values from 100 to 900 | 9 |
| Widths and kerning | Equal | Equal |
| Glyph images at 16 pixels | The difference from the static fonts is 2.5 % of the coverage or less | |

- Two static files are almost as large as the variable font, and a UI needs three weights or more.
- The comparison used 350 characters and all of their pairs at each weight. The widths have a difference of 1 pixel or less at a text size of 1024 pixels. The kerning is equal except for 9 pairs with rare characters, for which the files of Inter have different values.
- Inter also has an axis for the optical size, which makes large text narrower. Empennage does not use it. The text module does not know the display scale, thus the same text would have a different shape on a different monitor.

### How the font gets into the library

`src/text/inter/InterVariable.ttf` is the file of the release Inter 4.1. A CMake script writes its bytes into a C array during the build. A build thus needs no font tool and no download.

To update Inter, replace the two files in `src/text/inter`, then update the golden images.

### Sharp text

- FreeType moves horizontal edges to full pixels (the "light" mode of its auto-hinter). Small text is then sharp, and its width does not change.
- LVGL puts each glyph at a full pixel, thus Empennage rounds the width of each glyph together with its kerning.
- All renderers use the same images and positions. Golden images prove that they are equal for all compilers.
- Empennage does not read the environment variable `FREETYPE_PROPERTIES`, because it could change the text.

### Kerning

FreeType cannot read kerning that changes with the weight, and Inter has such kerning. Thus `emp_kerning.c` reads the table `GPOS`. It supports pairs of glyphs. It does not support ligatures or scripts that need a shaping library.

### Text shaping later

`emp_text_shape` changes a line of text into glyphs with positions. A shaping library can replace its implementation. LVGL measures text one character at a time, thus that version must also change how a label gets its width.

## Test fonts

`src/text/tests/fonts/make_test_fonts.py` made the small fonts of the tests. The fonts have simple shapes, thus a test can calculate their size.
