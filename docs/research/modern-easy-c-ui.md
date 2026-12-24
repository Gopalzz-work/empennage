# Modern, easy-to-use C UI libraries: research for Empennage

Date: 2026-12-24
Question: What makes a modern UI library easy to use, and what do C developers get from the best ones?

Method: primary sources only (project repos, official docs, release pages, author-written pages). Status tags: VERIFIED = read in the primary source. "excerpt" = read in a search-result excerpt of that page. NOT FOUND = no primary source found.

## 1. Clay (C layout library)
- Single 4.8k LOC clay.h, zero dependencies. Renderer-agnostic: outputs a sorted list of render primitives. VERIFIED. https://github.com/nicbarker/clay (repo pushed 2026-05-20; no release tag read).
- Numbers: about 3.5 MB for 8192 layout elements; 15 kB uncompressed .wasm built with clang; "microsecond layout performance". The README gives no test machine and no method. Treat as vendor claims. VERIFIED (claims only). Same URL.
- Steps: create arena (Clay_CreateArenaWithCapacityAndMemory), then per frame: Clay_UpdateScrollContainers, Clay_BeginLayout, declare layout, Clay_EndLayout. VERIFIED. Same URL.

## 2. Dear ImGui
- MIT. Immediate mode, renderer-agnostic, no external dependencies. Pushed 2026-12-23. VERIFIED. https://github.com/ocornut/imgui
- Demo: ImGui::ShowDemoWindow() shows the features. The code lives in imgui_demo.cpp. A third-party web version (imgui_explorer) with a source browser is linked from the README. VERIFIED. Same URL.
- Demo binaries: Windows 1.93.0, built 2026/10/15, master. VERIFIED. Same URL.
- Wiki: Getting Started guide, FAQ, Bindings page (C, C#, Rust, Zig and others). VERIFIED. https://github.com/ocornut/imgui/wiki/Bindings
- dear_bindings generates a C API and metadata for other languages. VERIFIED. Same URL.
- Docking and multi-viewports are wiki topics. VERIFIED (wiki index only). https://github.com/ocornut/imgui/wiki
- Charts: ImPlot, an immediate-mode GPU plotting library, with cimplot as a C binding. VERIFIED (excerpt). https://github.com/epezent/implot , https://github.com/cimgui/cimplot
- Time to first window: NOT FOUND.

## 3. LVGL 9.6.1 and LVGL Pro
- LVGL Open is MIT-licensed C. Release v9.6.1 is marked "Latest", dated 2026-12-16. It corrects four vulnerabilities, for example a heap overflow in the GIF decoder (affected: 8.1.0 to before 9.6.1). VERIFIED. https://github.com/lvgl/lvgl/releases
- Size, README: a typical UI needs about 100 kB RAM and 200-300 kB flash. The minimum is 32 kB RAM and 128 kB flash. "Typical UI" is not defined. VERIFIED. https://github.com/lvgl/lvgl
- XML is the recommended way to build UIs. It converts to plain LVGL C. Runtime loading costs about 60-70 kB extra flash and a few kB RAM (LVGL Runtime, licensed by contact). VERIFIED. https://lvgl.io/docs/open/xml , https://docs.lvgl.io/master/
- LVGL Pro has an XML Editor (autocomplete, live preview, C export), Online Share, a CLI (validate, C generation, UI tests in CI) and a Figma plugin. VERIFIED. https://lvgl.io/docs/pro
- Pricing: Community is free for non-commercial use. Product-based and seat licenses exist. "No royalties, no per-unit fees." Prices: NOT FOUND in the page text. VERIFIED (terms only). https://lvgl.io/pro/pricing
- Observer: subjects hold int, string, pointer, color, float or group values. Observers attach to a subject. Widgets bind to subjects (for example, label text). Needs LV_USE_OBSERVER (default 1). VERIFIED. https://lvgl.io/docs/open/main-modules/observer/observer
- Widgets: 35 widget pages, including Button, Button Matrix, Calendar, Chart, Checkbox, Drop-Down List, Keyboard, LED, List, Menu, Message Box, Roller, Scale, Slider, Spinbox, Spinner, Switch, Table, Tab View, Text Area, Tile View, Window. VERIFIED. https://lvgl.io/docs/open/widgets
- Scale widget: linear or circular scales with ticks and sections. VERIFIED (9.3 docs, excerpt). https://lvgl.io/docs/open/9.3/details/widgets/scale.html
- Browser: compile to HTML with Emscripten, develop in GitHub Codespaces, or use the LVGL Pro online preview. VERIFIED. https://lvgl.io/docs/open/integration/pc/browser
- AI: hosted read-only LVGL MCP server (https://lvgl.mcp.kapa.ai/) answers from docs and forum. Config file .mcp.json per project. VERIFIED. https://lvgl.io/docs/pro/ai
- Bindings beyond C and C++: NOT FOUND in these sources.

## 4. raylib and raygui
- raylib window steps: InitWindow(width, height, title), a WindowShouldClose loop, CloseWindow(). VERIFIED. https://www.raylib.com/cheatsheet/cheatsheet.html
- raylib claims bindings for more than 100 languages (BINDINGS.md). Vendor claim, no count method. VERIFIED. https://github.com/raysan5/raylib
- raygui: single header, immediate mode, Zlib. "+25 controls". Styling system for colors, font, metrics. Version 5.0 breaks the API: all functions return a result value. Pushed 2026-12-15. VERIFIED. https://github.com/raysan5/raygui
- Full raygui control list: NOT FOUND (not read in full).

## 5. SDL3
- SDL 3.2.0 official release, 2025-01-21. VERIFIED. https://github.com/libsdl-org/SDL/releases/tag/release-3.2.0
- Current preview: 3.5.2 pre-release, a beta of SDL 3.6. VERIFIED (date NOT FOUND). https://github.com/libsdl-org/SDL/releases
- Zlib license. VERIFIED. https://wiki.libsdl.org/SDL3/FrontPage
- Header style: include <SDL3/SDL.h>, a separate <SDL3/SDL_main.h> for main(), SDL_ function prefix, no SDLmain library. CMake configs no longer define SDL3_PREFIX-style variables. VERIFIED. https://wiki.libsdl.org/SDL3/README-migration

## 6. Slint
- Live preview in VS Code, a data editor that changes properties without recompiling, and a language server. VERIFIED. https://slint.dev/ , https://docs.slint.dev/latest/docs/slint/guide/tooling/vscode
- Languages: Rust, C++, JavaScript, Python. Runtime "less than 300KiB RAM" with a reactive property system. Vendor claim, no method. VERIFIED. https://slint.dev/
- Licenses: GPL, royalty-free, and a perpetual-fallback option. VERIFIED. https://slint.dev/
- Standard widgets read: Button, TabWidget. Full list: NOT FOUND. https://docs.slint.dev/latest/docs/slint/reference/std-widgets/views/tabwidget
- Charts, gauges, docking: NOT FOUND.

## 7. shadcn/ui and Radix Primitives
- "This is not a component library. It is how you build your component library." The CLI copies component source into your project (components/ui). VERIFIED. https://ui.shadcn.com/docs.md , https://ui.shadcn.com/docs/new
- Base components include Alert Dialog, Badge, Button, Calendar, Card, Chart, Checkbox, Combobox, Command, Data Table, Dialog, Input OTP, Native Select, Progress, Select, Sheet, Slider, Switch, Table, Tabs and Toast. VERIFIED (first part of the list read). https://ui.shadcn.com/docs/components
- Three primitive bases: Base UI, React Aria, Radix UI. VERIFIED. https://ui.shadcn.com/docs/components/base/dialog
- llms.txt is published at the site root. VERIFIED. https://ui.shadcn.com/llms.txt
- Radix Dialog: focus trapped when modal, Esc closes, Title and Description for screen readers, controlled or uncontrolled, modal or non-modal. VERIFIED. https://radix-ui.com/primitives/docs/components/dialog
- Radix components adhere to WAI-ARIA design patterns where possible. VERIFIED. https://www.radix-ui.com/primitives/docs/overview/introduction

## 8. Tailwind CSS v4.0
- Authors: full builds up to 5x faster, incremental up to 100x. On their own projects: full rebuilds over 3.5x faster, incremental over 8x faster. Conditions beyond "own projects": NOT FOUND. VERIFIED. https://tailwindcss.com/blog/tailwindcss-v4
- CSS-first configuration and design tokens as native CSS variables. VERIFIED. Same URL.

## 9. Packaging rules
- vcpkg curated registry. A port must install files that do not conflict with other ports. It must not test for other ports, except to declare a dependency. It must build in at least one official triplet in CI. Packaged components must be mature and actively maintained. Personal components go to custom registries. VERIFIED. https://learn.microsoft.com/en-us/vcpkg/contributing/maintainer-guide
- The exact "mature" test: NOT FOUND in the parts read.
- Conan Center does not package xxx-config.cmake or pkg-config files. Recipes use package_info(). VERIFIED. https://github.com/conan-io/conan-center-index/blob/master/docs/faqs.md , https://docs.conan.io/2.27/examples/tools/cmake/cmake_toolchain/use_package_config_cmake.html
- CMake install(EXPORT) writes an export file for installed targets. VERIFIED (excerpt). https://cmake.org/cmake/help/latest/command/install.html
- pkg-config .pc files hold compile and link flags. VERIFIED (excerpt). https://people.freedesktop.org/~dbn/pkg-config-guide.html
- xmake: add_requires and add_packages use official packages. VERIFIED (excerpt). https://xmake.io/guide/package-management/using-official-packages.html

## 10. Hot reload and live preview
- Hot reload in C: a raylib template rebuilds on save and keeps runtime state. It is a third-party template, not part of raylib. VERIFIED. https://github.com/alfredbaudisch/raylib_hot_reload_template
- Live preview: Slint and the LVGL Pro Editor. Clay and ImGui: NOT FOUND.
- Hot reload in LVGL: NOT FOUND. LVGL Runtime loads XML at run time. VERIFIED. https://lvgl.io/docs/open/xml

## Empennage component gap (10 components)
- Empennage has: button, label, checkbox, switch, slider, select, tabs, text input, dialog, table.
- LVGL adds chart, scale (gauge), spinner, roller, LED, list, menu, message box, spinbox, calendar, keyboard, tile view.
- shadcn/ui adds progress, toast, sheet, combobox, command, badge, alert, accordion, card, chart, calendar, input OTP.
- Radio group, tooltip and tree: NOT FOUND in the parts read.

## Techniques that Empennage can use

| Technique | Who uses it | Evidence URL | Expected effect | Cost or risk |
|---|---|---|---|---|
| Observer subjects that bind to widgets | LVGL | https://lvgl.io/docs/open/main-modules/observer/observer | Less glue code for state | Global state, heap per observer |
| Copy-in source model with an AI-readable index | shadcn/ui | https://ui.shadcn.com/docs.md | Users own and edit code | No upstream fixes without a CLI |
| Single-header distribution | raygui, Clay | https://github.com/nicbarker/clay | One-file install | Large header, API surface |
| Caller-supplied arena, no malloc | Clay | https://github.com/nicbarker/clay | Predictable memory | Fixed capacity to size |
| Live preview from source | Slint, LVGL Pro | https://slint.dev/ | Faster design loop | Large tool to build |
| Focus trap and Esc contract | Radix | https://radix-ui.com/primitives/docs/components/dialog | Keyboard behaviour by default | Test every component |
| llms.txt and MCP docs | shadcn/ui, LVGL | https://llmstxt.org/ , https://lvgl.io/docs/pro/ai | Agents use current APIs | Keep the file in sync |
| Browser build with Emscripten | LVGL, Clay | https://lvgl.io/docs/open/integration/pc/browser | Demo without install | Build and size work |
| Port rules: no file or symbol clashes, CI triplet | vcpkg | https://learn.microsoft.com/en-us/vcpkg/contributing/maintainer-guide | Clear package acceptance | CI on each triplet |
| Export CMake and pkg-config files | CMake, Conan | https://cmake.org/cmake/help/latest/command/install.html | Works with common consumers | Maintain two files |

## Not found
- Measured time to first window for any library above.
- LVGL Pro prices and seat costs.
- LVGL bindings beyond C and C++.
- Slint charts, gauges and docking.
- Clay or Dear ImGui hot reload, or a Clay live preview.
- Full raygui control list and raylib function count.
- The vcpkg "mature" test in full.
- Tailwind v4.0 release date and benchmark conditions.
- Measured results for any C library on Empennage's target hardware.
