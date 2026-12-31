# Changelog

No release exists yet. Ticket #41 is the release 1.0.

## Unreleased

### Added

- Styles as constant C structs with the names and the scales of Tailwind CSS: states, window widths, flex, grid and transitions.
- Themes that an app can change while it runs, a light and a dark theme, and theme files.
- Ten components: button, label, checkbox, switch, slider, select, tabs, text input, dialog and table.
- A Vulkan 1.3 renderer, and the software renderer of LVGL for a computer without a usable GPU.
- Windows and input on SDL3, the clipboard, more than one window, and messages from other threads.
- The inspector, the testkit, the gallery app, three small examples and the benchmark.
- CI for Windows and Linux, also for each push to `main`.
- `empennage/version.h` with the version, and `docs/versioning.md` with the public API and the rules for a change.
- Fuzz tests for theme files, fonts and UTF-8 text.
- `SECURITY.md`, `CONTRIBUTING.md`, the license list `THIRD_PARTY.md`, an SBOM, and a workflow for releases.
- `empennage_memory`, which measures the memory of each step of a start.
- An MCP server, with the option `EMP_BUILD_MCP`. A coding agent sees the running app and changes it as a preview.
- The build stops if the LVGL of the app has `LV_USE_SDL` or `LV_USE_DRAW_SDL` on. This code needs SDL2, which must not be in one program with SDL3.
- A window can have no border, a position, and stay above other windows (#109). `emp_window_position` reads the position, and an app can save it.
- `docs/display-scale.md`: how an app with plain LVGL widgets follows the display scale.

### Changed

- `LV_USE_FLOAT` of LVGL is 1 (#110). With the Vulkan renderer, lines, triangles and arcs can have a position between two pixels, thus a slow needle moves smoothly. MSVC can give the warning C4244 for an `int32_t` coordinate. `docs/build.md` tells how to use integers.
- The memory rule of the spec (#1): Empennage code allocates nothing in a steady frame. LVGL can allocate short blocks in a frame that draws, but the memory in use does not grow.
- A program with one button has 2.69 MB, not 4.47 MB (Windows, MSVC). ADR-0007 names the removed parts of SDL3 and FreeType. CI checks the size.
- A change between the light and the dark theme needs 4 ms to 7 ms of CPU time for 1,729 widgets, not 109 ms to 126 ms. `emp_theme_set` does not refresh the widgets for a change in an `lv_style_t` of the app any more, if the new theme has only new colors.
- A small app with the Vulkan renderer uses 100 MB of private memory, not 196 MB (AMD Radeon PRO W6800).

### Fixed

- An app does not crash if a window closes, or if the app stops, while a list still glides after a swipe with a finger.
- A dialog or an open list learns that its parent was deleted, also if there was no memory for the callback.
- An app can apply the first style of a widget and delete the widget in the same event.
- An app can remove the last style of a widget in an event of this widget.
