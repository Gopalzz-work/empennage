# Fonts

Empennage draws text with FreeType. The font family Inter 4.1 is a part of the library, and an app can add its own font files. `empennage/font.h` is the public interface.

## Select the font in the library

The CMake option `EMP_FONT` selects the font. Set it before you add Empennage:

```cmake
set(EMP_FONT latin)
```

| Value | Font | Size |
| --- | --- | --- |
| `full` | Inter with all of its 2,852 characters: Latin, Greek, Cyrillic and many symbols. This is the default. | 880 KB |
| `latin` | Inter with 1,133 characters: Latin letters, also those of Vietnamese, punctuation, currencies, arrows and the characters of the components. | 243 KB |
| `none` | No font. The app must add one. | 0 |

- `latin` and `full` give the same pixels for the characters that both have. The test `text_latin` proves it.
- If a user can type text, for example a name, use `full` or add a fallback font. With `latin`, a Greek or Cyrillic letter is a rectangle with the word "MISSING".
- `docs/build.md` has the size of a program with each value.

### An app without Inter

With `none`, call `emp_font_add` after `emp_start` and before the first `emp_window_open`:

- **The first font of the app replaces Inter.** The default theme and each unknown family use its family, and it also supplies the characters that the other fonts do not have. The app does not have to change the theme.
- **Characters of the components:** a checkbox and a select show U+2713 (a check mark), and a select shows U+2304 (an arrow that points down). If your font does not have them, add a fallback font that has them.
- **A missing character** has the first glyph of the first font. In most fonts, this is an empty rectangle.
- **Without a font,** the log has one error at the first text. It names `EMP_FONT` and `emp_font_add`. The text then has the font of LVGL, which has one size and only ASCII characters.

## The license of Inter

The code of Empennage has the MIT license, but Inter has the SIL Open Font License 1.1. With `EMP_FONT` set to `full` or `latin`, each app that contains Empennage also contains Inter. Thus an app must obey these rules:

- **Give the license to the user.** Each copy of the app must contain the copyright notice and the license text. Copy `src/text/inter/LICENSE.txt` into the folder of the app, or show the text in the app, for example in an "About" window.
- **Do not sell the font alone.** You can sell an app that contains it.
- **If you change the font file,** the new file must keep the same license.

With `EMP_FONT` set to `none`, the app does not contain Inter, and the license text of Inter is not necessary. The license of your own font applies.

The license applies only to the font. It does not change the license of your app or of your documents.

With each value, an app also contains the default font of LVGL, which has parts of Montserrat and Font Awesome 5. Both have the same license as Inter. [THIRD_PARTY.md](../THIRD_PARTY.md) has the links to their license texts.

FreeType has its own license. It asks you to name the FreeType project in the documentation of your app.

## Add a font

<!-- code: in a function -->
```c
const emp_font_desc_t font = {.family = "Brand", .path = "fonts/Brand.ttf"};
if (emp_font_add(&font) != EMP_OK) {
    /* The log contains the reason. */
}
```

- The file is a TrueType or OpenType file (`.ttf`, `.otf`), or the first font of a collection (`.ttc`). It must have outlines and a table of Unicode characters. Compressed files (`.woff`, `.woff2`) are not supported.
- **Weights:** add one variable font, or one file for each weight with the same family name. If a weight does not exist, the text uses the closest one. The order is that of CSS. Empennage does not make a font bold itself. Of two files with the same weight, the app gets the last one.
- **Fallback:** a font with `.fallback = true` also supplies the characters that a different family does not have. The order is: the family of the text, the fallback fonts in the order of `emp_font_add`, Inter (or the font that replaces it), and the default font of LVGL, which has the `LV_SYMBOL` characters. If no font has a character, the text shows a rectangle with the word "MISSING".
- **Open at the first use:** the face of a fallback font opens when a text has a character that the fonts before it do not have. LVGL measures a text before it draws it, thus the first frame has the correct letters. An app with only Latin text in Inter opens no fallback font. An `LV_SYMBOL` character or a character that no font has opens all of them, because Empennage must look in each one. The test `text_open_faces` proves it.
- **Damaged files:** `emp_font_add` reads and checks the file at once, also for a fallback font. It compares the checksum of each table in the file, because FreeType accepts a font with damaged outlines. The one exception is the table `head`, because some good fonts have a wrong checksum there. A test with 796 fonts of Windows found no other difference.
- **Memory:** Empennage reads a file into memory one time and keeps it until `emp_stop`.

### Text that is visible already

An app can add a font while it runs. All fonts that exist then get the new file, and LVGL measures all text again before the next frame:

- A character that was missing appears.
- A text whose family was unknown changes from Inter to the new family. Its line height can still be that of Inter until the theme or the display scale changes. Thus add a font before a theme uses its family.
- Text can become wider or narrower, thus the layout can change.

## Subpixel text

Each pixel of a usual monitor has a red, a green and a blue part side by side. Subpixel text uses them to look sharper. Only the Vulkan renderer has it, and the software renderer always draws grayscale text.

An app does not have to do anything. `subpixel_text` in `emp_config_t` changes the default:

| Value | Text |
| --- | --- |
| `EMP_SUBPIXEL_AUTO` | The order of the parts and the font settings that the system reports |
| `EMP_SUBPIXEL_OFF` | All text is grayscale. |
| `EMP_SUBPIXEL_RGB`, `EMP_SUBPIXEL_BGR` | The app knows the order, for example from its own settings. The system has no effect. |

All text is grayscale if the GPU has no dual-source blending. `emp_renderer_info` reports this. With subpixel text, these items are also grayscale:

- turned text
- text in a widget that LVGL draws into a layer first: a widget with an opacity, a rotation or a scale, and the rows at the corners of a widget with `clip = EMP_CLIP_ROUNDED`. If a corner ends in the middle of a line of text, the upper and the lower part of this line are different.
- characters from a font of LVGL, for example `LV_SYMBOL_OK`, and characters that are wider than 682 display pixels

### What the system reports

| System | Order | The user turned off subpixel text | New settings |
| --- | --- | --- | --- |
| Windows | For each monitor: `PixelStructure` in the registry [1]. If it is missing, `SPI_GETFONTSMOOTHINGORIENTATION` for all monitors [2] | `SPI_GETFONTSMOOTHING` and `SPI_GETFONTSMOOTHINGTYPE` [2], and `ClearTypeLevel` for each monitor [1] | The text changes when the window gets the focus again. |
| X11 | `Xft.rgba` in the X resources, one value for all monitors [3] | `Xft.antialias` in the X resources [3] | The app must start again, because Xlib reads the resources one time. |
| Wayland | Not used, thus the text is grayscale | | |

- A turned monitor gives grayscale text, because its parts are in a different direction. On X11, SDL3 does not know if a monitor is turned. Each monitor that is higher than wide then counts as turned.
- A missing or unknown value gives grayscale text.
- If a window moves to a monitor with a different order, its text changes at the next frame. Two windows can have different orders at the same time.
- **Wayland:** `wl_output` reports the order of a monitor [4], but Wayland does not report the font settings of the user. GNOME keeps them in its own settings, and the default there is grayscale text [5]. An app that uses only `wl_output` ignores these settings. GTK 4 also has only grayscale text [6]. An app can select an order in its configuration.
- SDL3 3.4 has no function for the order or for the font settings.

Sources:

1. [ClearType Registry Settings](https://learn.microsoft.com/en-us/dotnet/desktop/wpf/advanced/cleartype-registry-settings). The document puts `PixelStructure` below `HKEY_LOCAL_MACHINE`. A test with DirectWrite on Windows 11 showed that Windows also reads it from `HKEY_CURRENT_USER`. The value of the user is stronger there, and Empennage does the same.
2. [SystemParametersInfoW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-systemparametersinfow)
3. The X resources of the library Xft. `src/xftdpy.c` of libXft 2.3.8 reads them with `XGetDefault`, and Empennage does the same. The values of `Xft.rgba` are `rgb`, `bgr`, `vrgb`, `vbgr` and `none`. Only the first two are horizontal.
4. The event `geometry` of `wl_output` in [wayland.xml](https://gitlab.freedesktop.org/wayland/wayland/-/blob/main/protocol/wayland.xml)
5. `font-antialiasing` and `font-rgba-order` in the schema `org.gnome.desktop.interface`
6. [Gtk.Settings:gtk-xft-rgba](https://docs.gtk.org/gtk4/property.Settings.gtk-xft-rgba.html)

## Limits

| Limit | Value | At the limit |
| --- | --- | --- |
| Font files of the app | 32 | `emp_font_add` returns `EMP_ERROR_LIMIT_REACHED` |
| Different fonts: family, weight and size | 1024 | The log has one warning, and new text uses the most similar font that exists |
| Faces: one font file with one weight | 256 | The log has one warning, and text with a new weight uses the most similar font that exists. Each new weight needs one face of its family, one of Inter and one of each fallback font that a text needs. A fallback font without a free face uses its open face with the closest weight. An app reaches the limit only with many variable fallback fonts. |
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

`src/text/inter/InterVariable.ttf` is the file of the release Inter 4.1. `InterLatin.ttf` is the smaller file for `latin`. A CMake script writes the bytes of one of them into a C array during the build. A build thus needs no font tool and no download.

To make `InterLatin.ttf` again, for example with more characters, change the list in `make_latin_font.py` and run these commands. They need Python:

```sh
python -m pip install fonttools==4.69.1
python src/text/inter/make_latin_font.py
```

- The same version of fonttools gives the same bytes.
- The script removes the characters that are not in its list, the features that Empennage does not use, and the axis for the optical size.
- Do not remove the raised and lowered letters. The auto-hinter of FreeType measures them, and characters such as U+00B2 then get different pixels.
- The new file keeps the copyright notice and the license of Inter, as the license demands.

To update Inter, replace `InterVariable.ttf` and `LICENSE.txt` in `src/text/inter`, and make `InterLatin.ttf` again. Then update the golden images.

### Sharp text

- FreeType moves horizontal edges to full pixels (the "light" mode of its auto-hinter). Small text is then sharp, and its width does not change.
- LVGL puts each glyph at a full pixel, thus Empennage rounds the width of each glyph together with its kerning.
- All renderers use the same images and positions. Golden images prove that they are equal for all compilers.
- Empennage does not read the environment variable `FREETYPE_PROPERTIES`, because it could change the text.

### Subpixel images

FreeType has two methods for subpixel images, and a build option selects one of them. Empennage uses the method with the filter.

| | Harmony (the default of FreeType) | With a filter (`FT_CONFIG_OPTION_SUBPIXEL_RENDERING`) |
| --- | --- | --- |
| Method [1] | It draws each letter three times, with a distance of one third of a pixel. | It draws a letter with three times the width. A filter then gives a part of each value to the parts beside it. |
| Letters with one shape, for example "l" | No color | No color |
| Letters whose shapes overlap, for example "4", "K", "x" and "{" | The sums of the three colors in a row can have a difference of 131, where a full pixel is 255. The user sees a colored point. | The largest difference is 8. |
| Color difference in a pixel at a text size of 16 pixels, average | 82 from 255 | 72 from 255 |
| Width of an image, average | | 0.5 to 0.8 pixels more |

- The comparison used 79 characters of Inter with a weight of 400 and text sizes from 12 to 24 pixels. The letters of a variable font can have shapes that overlap. FreeType then calculates a wrong coverage for some pixels at the edges of these shapes, and the error depends on the position. Harmony draws the three colors at different positions, thus each color gets a different error. The filter divides an error between all three colors.
- Empennage uses the filter `FT_LCD_FILTER_DEFAULT`. FreeType describes it as the more tolerant one for a monitor whose colors are not exact [1]. The filter `FT_LCD_FILTER_LIGHT` gives sharper text with more color: the average is 83 from 255. The library Xft also has the default filter as its default.
- The test `text_glyph_image` finds a colored letter.
- An app can supply its own FreeType without this option. The text then uses Harmony.
- **License:** the filter is a part of FreeType, with the same license as the rest of FreeType.
- **Patents:** Microsoft had patents for this method. The FreeType project states that all of them have expired worldwide since August 2019 [2]. For this reason, FreeType removed its patent warnings in May 2020 [3].

Sources:

1. The description of "Subpixel Rendering" in `include/freetype/ftlcdfil.h` of FreeType 2.15.0
2. [FreeType and Patents](https://freetype.org/patents.html)
3. `docs/oldlogs/ChangeLog.210` of FreeType 2.15.0, 2020-05-11 and the entry after it

### Kerning

FreeType cannot read kerning that changes with the weight, and Inter has such kerning. Thus `emp_kerning.c` reads the table `GPOS`. It supports pairs of glyphs. It does not support ligatures or scripts that need a shaping library.

### Text shaping later

`emp_text_shape` changes a line of text into glyphs with positions. A shaping library can replace its implementation. LVGL measures text one character at a time, thus that version must also change how a label gets its width.

## Test fonts

`src/text/tests/fonts/make_test_fonts.py` made the small fonts of the tests. The fonts have simple shapes, thus a test can calculate their size.
