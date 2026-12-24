# Lightweight C UI: how small C UI libraries stay small

Date: 2026-12-24
Question: How do the authors of the smallest and fastest C (or C-API) UI libraries keep them lightweight, and which techniques can Empennage use?

Tags: VERIFIED = read in the primary source. NOT FOUND = searched, no primary source gave the value. Vendor numbers without a stated method are marked "no method".

## 1. Clay (nicbarker/clay)

- What: C layout library, flex-like model, renderer agnostic.
- How: one header, clay.h, with zero dependencies. Static arena, no malloc or free. The app supplies memory sized by Clay_MinMemorySize(). Output is a sorted list of render primitives. VERIFIED: https://github.com/nicbarker/clay
- Numbers (README, no version, current main): 4.8k LOC clay.h; ~3.5 MB for 8192 layout elements; about 15 KB uncompressed wasm. VERIFIED quotes, no method given.
- Startup, idle CPU: NOT FOUND.

## 2. Nuklear

- Immediate mode, ANSI C89, public domain, no dependencies. VERIFIED: https://github.com/Immediate-Mode-UI/Nuklear
- Fixed memory: nk_init_fixed(&ctx, memory, size, &font). Small codebase, about 18 kLOC. Modules can be left out at compile time. VERIFIED (same page).
- Size in bytes, RAM at run time, startup, idle CPU: NOT FOUND.

## 3. microui (rxi)

- About 1100 sloc of ANSI C. Works in a fixed-size memory region with no extra allocation. Draws nothing itself; the app renders the command list. VERIFIED: https://github.com/rxi/microui (last push 2024-08-13).

## 4. Dear ImGui

- Self-contained, no external dependencies. VERIFIED: https://github.com/ocornut/imgui (last push 2026-12-23).
- The default font can be removed. IMGUI_DISABLE_DEFAULT_FONT saves about 26 KB. VERIFIED: https://github.com/ocornut/imgui/blob/master/docs/FONTS.md
- Memory: a typical frame should not allocate. Allocation happens when content grows. VERIFIED, but only in imgui.cpp at v1.73 (2020): https://raw.githubusercontent.com/ocornut/imgui/v1.73/imgui.cpp
- Total binary size, startup, idle CPU: NOT FOUND.

## 5. raygui (raysan5)

- Immediate mode, no retained data, 25+ controls, a standalone mode for other graphics libraries. VERIFIED: https://github.com/raysan5/raygui (Zlib, last push 2026-12-15).
- Built-in icon set: 512 icons of 16x16 pixels at 1 bit each, stored as a 4096-byte array. VERIFIED: same page.
- Total binary size and RAM: NOT FOUND.

## 6. LVGL (Empennage uses 9.6.1)

- Published requirements (versions 9.0 to 9.5, plus a repo commit): static RAM about 2 kB; stack over 2 kB (8 kB recommended); heap over 2 KB (48 kB recommended with many widgets), set by LV_MEM_SIZE. Flash over 64 kB for essential parts (180 kB recommended). VERIFIED: https://docs.lvgl.io/9.0/intro , https://lvgl.io/docs/open/9.5/introduction/requirements , https://github.com/lvgl/lvgl/blob/0e7f96a7fdee996827def88d5c4c7dab92905703/docs/src/introduction/requirements.mdx
- The figures are recommendations. The pages state no measurement conditions. The 9.6.1 figures: NOT FOUND.
- Feature removal: disable widgets, file system and GPU in lv_conf.h. Use partial rendering and a smaller display buffer. VERIFIED: https://github.com/lvgl/lvgl/blob/0e7f96a7fdee996827def88d5c4c7dab92905703/docs/src/introduction/faq.mdx
- Redraw rule: refresh only once before each display refresh, and only when the change shows on screen. VERIFIED: same FAQ.

## 7. Sokol (floooh/sokol)

- Header-only C. Define SOKOL_IMPL in exactly one translation unit. Select exactly one backend. VERIFIED: https://github.com/floooh/sokol (last push 2026-12-23).
- Claim: the headers "add only minimal size overhead to executables". VERIFIED quote, no number, no method.
- Sizes and idle CPU: NOT FOUND.

## 8. RAD Debugger UI and Ryan Fleury

- Fleury, "UI, Part 2" (2022-05-09): explains immediate-mode UI and rejects retained-mode widget lifetimes. VERIFIED: https://ryanfleury.substack.com/p/ui-part-2-build-it-every-frame-immediate
- Arena article (2022-09-23): an arena is a linear allocator. "In virtually every case, a large number of allocations can be bucketed into the same arena." Per-allocation free disappears. VERIFIED: https://rfleury.com/p/untangling-lifetimes-the-arena-allocator
- RAD Debugger: needs MSVC or Clang. The default build is not optimized. Release build: build.bat release. VERIFIED: https://github.com/EpicGamesExt/raddebugger . A DeepWiki page calls the UI immediate mode. That is a secondary source and is not used as proof.
- RAD UI size, RAM, startup, idle CPU: NOT FOUND.

## 9. Slint (competitor)

- "The Slint runtime fits in less than 300KiB RAM." VERIFIED quote at https://slint.dev/embedded and https://slint.dev/esp32. Vendor marketing, no method, no version.
- Port to a Raspberry Pi Pico: RP2040 with 264 KB RAM and 2 MB flash. The blog covers framebuffer and line-buffer rendering. VERIFIED: https://slint.dev/blog/porting-slint-to-microcontrollers (post date NOT FOUND).
- Flash size of the runtime, startup, idle CPU: NOT FOUND.

## 10. Sciter (competitor)

- "A single, compact DLL of 5+ Mb." "10+ times smaller than Electron or Qt." VERIFIED at https://sciter.com/ . Vendor marketing, no method.
- Measured table (2016-11-27): scapp.exe 4.1 MB, HTML/CSS/scripts 1 MB, total 5.1 MB, on disk, for a sample IDE. VERIFIED: https://sciter.com/htmlcss-desktop-ui-solutions-distribution-sizes/ . Sciter version and current build: NOT FOUND.

## 11. Build techniques (owner sources)

- MSVC /Gy: one COMDAT per function. VERIFIED: https://learn.microsoft.com/en-us/cpp/build/optimization-best-practices?view=msvc-170
- MSVC /OPT:REF: removes unreferenced COMDATs. It is on by default unless /DEBUG is set, and it disables incremental linking. VERIFIED: https://learn.microsoft.com/en-us/cpp/build/reference/opt-optimizations?view=msvc-170
- MSVC /OPT:ICF: folds identical code. Microsoft recommends /OPT:REF,ICF on 64-bit. /GL enables whole-program optimization. /O1 minimizes size. VERIFIED: optimization best practices page (same URL).
- GCC -Os: optimize for size. VERIFIED: https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html
- GCC -ffunction-sections -fdata-sections with --gc-sections: ld documents --gc-sections. VERIFIED: https://sourceware.org/binutils/docs/ld/Options.html . The GCC manual text for -ffunction-sections was NOT FOUND in the fetched page. The GCC source message is "Place each function into its own section." (https://gcc.gnu.org/pipermail/gcc-cvs/2026-July/459078.html, partial).
- LTO: LVGL advises -flto. VERIFIED: LVGL FAQ above. LLVM defines LTO as intermodular optimization at link time: https://llvm.org/docs/LinkTimeOptimization.html
- SDL3 (CMake, main branch fetched 2026-12-24, not a release tag): 13 subsystems (Audio, Video, GPU, Render, Camera, Joystick, Haptic, Hidapi, Power, Sensor, Dialog, Tray, Notification) and 87 dep_option switches. VERIFIED: https://raw.githubusercontent.com/libsdl-org/SDL/main/CMakeLists.txt . SDL_SHARED and SDL_STATIC: https://github.com/libsdl-org/SDL/blob/main/docs/README-cmake.md . Size effect: NOT FOUND.
- FreeType (master, fetched 2026-12-24): FT_CONFIG_OPTION_DISABLE_STREAM_SUPPORT, FT_CONFIG_OPTION_NO_ASSEMBLER. Codecs are opt-in: ZLIB, BZIP2, PNG, HARFBUZZ, BROTLI, SVG. FT_CONFIG_MODULES_H selects the static module list. VERIFIED: https://raw.githubusercontent.com/freetype/freetype/master/include/freetype/config/ftoption.h . Size effect: NOT FOUND.

## Techniques that Empennage can use

| Technique | Who uses it | Evidence URL | Expected effect | Cost or risk |
|---|---|---|---|---|
| Static arena, no malloc | Clay | github.com/nicbarker/clay | Bounded, known memory | The app must size the arena |
| Caller-owned fixed memory | microui, Nuklear | github.com/rxi/microui | No hidden heap use | Caller owns the memory |
| Per-frame or per-screen arena | Fleury, RAD Debugger | rfleury.com/p/untangling-lifetimes-the-arena-allocator | One free step per frame | Strict lifetime rules |
| Immediate mode, no retained tree | raygui, Dear ImGui, Nuklear | github.com/raysan5/raygui | Less state to sync | Rebuild cost while idle, unless gated |
| Redraw only on visible change | LVGL | lvgl FAQ (commit 0e7f96) | Less idle CPU and GPU work | Needs dirty-region tracking |
| Partial rendering, small buffers | LVGL | lvgl FAQ | Lower RAM | More draw calls |
| Compile-time feature switches | LVGL lv_conf.h, SDL3 CMake, FreeType ftoption.h | URLs above | Smaller binary | Test matrix per feature set |
| -ffunction-sections, --gc-sections, /Gy, /OPT:REF,ICF | GCC, Clang, MSVC | binutils ld docs; MS docs | Dead code removed at link | /Gy hinders debugging; check the map file |
| -Os, /O1 for cold code | GCC, MSVC | gcc.gnu.org Optimize-Options | Smaller code | Slower; apply per file |
| LTO (-flto, /GL) | LVGL, LLVM, MSVC | llvm.org LTO docs | Wider dead-code removal | Longer builds |
| Single header or single translation unit | Sokol, Clay, Nuklear | sokol README | Simple integration | Compile time |
| Remove the default font | Dear ImGui | docs/FONTS.md | About 26 KB saved (ImGui) | Needs a font delivery path |

## Not found

- Startup time and idle CPU for every project in this list.
- Measured binary size for Clay, Nuklear, microui and Dear ImGui.
- Any LVGL figure for version 9.6.1. The published figures come from 9.0 to 9.5.
- Slint measurement method, version and date.
- Current Sciter size. The only measured table is from 2016.
- RAD Debugger UI size and RAM.
- GCC manual text for -ffunction-sections, and measured gains for SDL3 and FreeType options.
- Clay sections on retained mode and visibility culling. The fetched text has the headings only.
