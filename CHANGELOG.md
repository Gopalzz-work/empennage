# Changelog

No release exists yet. Ticket #41 is the release 1.0.

## 1.1.0 (not released)

Empennage is small, starts with less work, and is ready for coding agents. This version comes after 1.0. The spec is #63.

### Added

- CI opens windows on Wayland, in the compositor labwc (#64).
- `empennage_memory` has `--limit` (#65). It returns an error above the limit, and CI uses it.
- The CMake options `EMP_RENDERER_VULKAN` and `EMP_RENDERER_SOFTWARE` (both on) leave out one renderer (#67). `emp_start` returns `EMP_ERROR_NOT_SUPPORTED` for the missing one, and the log names the option.
- The CMake option `EMP_FONT`: `full` (default), `latin` (Inter with 1,133 characters, 243 KB in place of 880 KB) or `none` (#68). With `none`, the first font of the app replaces Inter, also in the default theme.
- The benchmark shows the parts of the start time: SDL3, LVGL and fonts, the Vulkan device, the pipelines, the first layout, the first frame and the image on the screen (#71). `--compare` still reads older results.
- `pipeline_cache_file` in `emp_config_t` names a file that keeps the compiled Vulkan pipelines for the next start (#73). `emp_stop` writes it. The default is no file.
- The option `EMP_BUILD_TESTKIT` builds only `empennage::testkit`, for the tests of an app (#81).
- `examples/app_with_test`, a small app with a test and a golden image (#81).
- `emp_test_key('c', EMP_MODIFIER_CONTROL)` is Ctrl+C (#82). The same is true for X, V and A.
- `emp_test_find` in `testkit.h` finds a widget by its role and its name (#83). If none or several match, the log lists the candidates.
- `emp_box_create` (`box.h`), a container for rows, columns and grids (#84). It has no space, border or scrolling, keeps the text color of its parent, and shows the full focus ring of its children.
- A dialog can have a default button: set `is_default` in `emp_dialog_button_t` (#85). Enter selects it if no other button has the focus.
- `docs/api-guide.md` has the full public interface on one page, and `llms.txt` tells a coding agent what to read first (#87).
- `docs/from-lvgl.md` helps a developer who knows LVGL (#87).
- `examples/starter`, an app to copy, with a form, a test with a golden image, `AGENTS.md` and `.mcp.json` (#88).
- The tool `get_widget_tree` of the MCP server returns the values of the components, and the states `read_only` and `error` of a text input (#91).
- `get_widget_tree` has the arguments `role` and `name`, and returns only the widgets that fit (#92).
- `emp_mcp_start_with` and `emp_mcp_desc_t` (#93). With `allow_input`, a coding agent can use the running app. Input is off by default.
- The MCP tools `click`, `press_key`, `type_text` and `scroll` (#93).
- The MCP tool `wait_for` (#94). A coding agent waits until a widget is visible, is gone or has a value, or until no transition runs.
- The MCP tool `get_log` (#95). A coding agent reads the last 200 messages of Empennage, with a filter for new messages and for the level.

### Changed

- On Wayland, the software renderer shows its images through shared memory (ADR-0014) (#66). It needs no OpenGL driver, and a window with one button uses 6.5 MB of private memory, not 43 MB.
- On Linux, the SDL3 that Empennage builds has no render module (#66). An app that uses `SDL_Renderer` must supply its own SDL3.
- The Vulkan renderer allocates its table of images at the first image, and the table grows (#69). Each app needs 288 KB less static memory.
- The first example selects the software renderer, because a small window uses 8 MB of memory with it and 100 MB with Vulkan on Windows (#70). Vulkan stays the default. `docs/renderers.md` has a table that helps to choose.
- The Vulkan renderer makes a pipeline in the first frame that needs it (#72). An app without a blur never makes the blur pipelines.
- If the driver cannot make a pipeline, the renderer draws the frame again (#72). If all tries fail, only the items of this pipeline are missing.
- A fallback font opens only when a text needs one of its characters (#74). `emp_font_add` still checks the file at once.
- `emp_test_key` obeys the rules of a real window (#82). A key that a window ignores, for example Ctrl+S or a plain letter, returns `EMP_ERROR_NOT_SUPPORTED`. Use `emp_test_text` for characters.
- A container that `create_widget` of the MCP server makes is now a box (#84). Without a size, it is as large as its content.
- With GCC or Clang and `-Wextra`, `{"OK", EMP_BUTTON_PRIMARY}` for a dialog button can now give a warning (#85). Use field names, as `docs/versioning.md` says.
- `docs/testing-apps.md` describes the tests of an app (#86). `docs/platforms.md` names the limits for mouse buttons, shortcuts and the name of the app in the taskbar.
- `get_widget_tree` of the MCP server returns one short line for each component and text (#92). `"all": true` gives the full tree as before. Copy the new program `empennage_mcp` together with the library.

## Unreleased

Empennage is a UI framework for desktop apps in C11, on LVGL. "Changed" and "Fixed" compare this version with the first code on `main`.

### Tested versions

| Dependency | Release tag |
| --- | --- |
| LVGL | `v9.6.1` |
| SDL3 | `release-3.4.22` |
| FreeType | `VER-2-15-0` |
| mimalloc | `v3.7.3` |
| Vulkan headers | `v1.4.372` |

CI tests Windows x64 with MSVC, and Ubuntu 24.04 with GCC on x64 and ARM64 and with Clang on x64. It runs the Vulkan tests on Ubuntu 26.04 with the software driver of Mesa. `docs/platforms.md` lists what nobody tested, and the known limits.

### Added

- Styles as constant C structs with the names and the scales of Tailwind CSS: states, window widths, flex, grid and transitions.
- Themes that an app can change while it runs, a light and a dark theme, and theme files.
- Ten components: button, label, checkbox, switch, slider, select, tabs, text input, dialog and table.
- A Vulkan 1.3 renderer, and the software renderer of LVGL for a computer without a usable GPU.
- Windows and input on SDL3, the clipboard, more than one window, and messages from other threads.
- The inspector, the testkit, the gallery app, three small examples and the benchmark.
- CI for Windows and Linux, also for each push to `main`, and for Linux on ARM64 (#98).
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
- `THIRD_PARTY.md` and the SBOM name the fonts in LVGL (Montserrat and Font Awesome 5) and the code of other authors in SDL3 and FreeType.
