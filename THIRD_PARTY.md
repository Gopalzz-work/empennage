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

- FreeType has two licenses, and you select one. This table uses the FreeType License (FTL). The other one is GPL-2.0-or-later.
- If your app supplies its own copy of a project, use the license of that copy.
- This table is a help and not legal advice. The license files of the projects are the rules.

This command writes the same list as an SBOM in the CycloneDX 1.6 format:

```sh
cmake -D OUTPUT=empennage.cdx.json -P tools/sbom/sbom.cmake
```
