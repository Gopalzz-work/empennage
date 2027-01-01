# Third-party software

A program with Empennage contains the code of these projects. Your app must obey their licenses. The versions are those of `cmake/EmpPins.cmake`.

| Project | Version | License (SPDX) | What your app must do |
| --- | --- | --- | --- |
| [Empennage](LICENSE) | the release | MIT | Give the copyright notice and the license text to the user |
| [LVGL](https://github.com/lvgl/lvgl) | `v9.6.1` | MIT | Give the copyright notice and the license text to the user |
| [SDL3](https://github.com/libsdl-org/SDL) | `release-3.4.22` | Zlib | Do not claim that you wrote it. If you change it, say so. |
| [FreeType](https://github.com/freetype/freetype) | `VER-2-15-0` | FTL | Name the FreeType project in the documentation of the app |
| [mimalloc](https://github.com/microsoft/mimalloc) | `v3.7.3` | MIT | Give the copyright notice and the license text to the user |
| [Vulkan headers](https://github.com/KhronosGroup/Vulkan-Headers) | `v1.4.372` | Apache-2.0 OR MIT | Give the license text to the user. Empennage uses only the C headers. |
| [Inter](src/text/inter/LICENSE.txt) | 4.1 | OFL-1.1 | Give the copyright notice and the license text to the user. Do not sell the font alone. |
| [Montserrat](https://github.com/JulietaUla/Montserrat) | in LVGL `v9.6.1` | OFL-1.1 | As for Inter. [License text](https://github.com/lvgl/lvgl/blob/v9.6.1/scripts/generators/built_in_font/font_license/Montserrat/OFL.txt) |
| [Font Awesome 5 Free](https://fontawesome.com) | in LVGL `v9.6.1` | OFL-1.1 | As for Inter. [License text](https://github.com/lvgl/lvgl/blob/v9.6.1/scripts/generators/built_in_font/font_license/FontAwesome5/LICENSE.txt) |

- With the CMake option `EMP_FONT=none`, an app does not contain Inter, and its license text is not necessary.
- The default font of LVGL, `lv_font_montserrat_14`, is in each app. LVGL made it from Montserrat and from the symbols of Font Awesome. Empennage uses it for the `LV_SYMBOL` characters.
- FreeType has two licenses, and you select one. This table uses the FreeType License (FTL). The other one is GPL-2.0-or-later.
- If your app supplies its own copy of a project, use the license of that copy.
- The tables are a help and not legal advice. The license files of the projects are the rules.

## Code of other authors in the dependencies

SDL3 and FreeType contain code of other authors. The linker puts these parts into an app:

| Part | In | License (SPDX) | What your app must do |
| --- | --- | --- | --- |
| [stb_image](https://github.com/nothings/stb) 2.30 | SDL3 | MIT OR Unlicense | Nothing, if you select the Unlicense |
| Controller types of Valve | SDL3 | Zlib | As for SDL3 |
| [zlib](https://github.com/madler/zlib) 1.3.1 | FreeType | Zlib | As for SDL3 |
| Hash functions, `src/base/fthash.c` | FreeType | MIT | Give the copyright notice and the license text to the user |
| Key symbols, `src/events/imKStoUCS.c` | SDL3, only on Linux | MIT | Give the copyright notice and the license text to the user |
| Monitor data, `src/video/x11/edid-parse.c` | SDL3, only on Linux | MIT | Give the copyright notice and the license text to the user |
| Settings of X11, `src/video/x11/xsettings-client.c` | SDL3, only on Linux | A short license that is similar to MIT | Give the copyright notice and the license text to the user |
| Wayland protocols, `wayland-protocols/*.xml` | SDL3, only on Linux | MIT and similar licenses | Give the copyright notices and the license texts to the user |

The first lines of a file have its copyright notice and license text, if it has one. The Wayland protocol `pointer-gestures-unstable-v1.xml` has none. For stb_image, they are at the end of `src/video/stb_image.h`. This list comes from the link maps of `examples/fetch_content` on Windows and on Ubuntu 24.04. An app that calls more functions of SDL3 can contain more parts.

## SBOM

This command writes the list of the projects, the fonts, stb_image and zlib as an SBOM in the CycloneDX 1.6 format:

```sh
cmake -D OUTPUT=empennage.cdx.json -P tools/sbom/sbom.cmake
```
