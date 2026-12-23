# Platforms, tests and known limits

The table in the [README](../README.md#platforms) names the systems and the compilers. This page describes what the tests do not prove, and what Empennage cannot do yet. [testing.md](testing.md) lists each test with a window.

## Not tested

- **Vulkan on real GPUs:** CI has no GPU. It uses the software driver of Mesa on Linux. The Vulkan renderer was also tested on one Windows computer with an AMD GPU. There is no test result for a GPU of NVIDIA or Intel.
- **A real reset of the GPU driver:** the tests return the errors of a reset from a Vulkan library for tests. [testing.md](testing.md#tests-of-errors-and-a-driver-reset) has a manual test with a real one.
- **Wayland:** SDL3 supports it, and the build contains it, but no CI job uses it.
- **MinGW-w64:** the repo has presets for GCC and Clang on Windows, but no CI job uses them.
- **Real devices:** the tests send the events of a mouse, a touch screen and a keyboard. They do not use the devices.
- **Several monitors:** monitors with different scales or frequencies have a manual test in [testing.md](testing.md#test-with-two-monitors).
- **32-bit and ARM processors**

## Known limits

**Build**

- MSVC: an incremental build sometimes fails with `LNK1235` (a corrupt `empennage.lib`). Delete the library and build again. The cause is not known yet.
- MinGW: the first configure step can take more than 5 minutes.
- Only LVGL 9.6.1 is tested. The development version of LVGL after it does not compile with the Vulkan renderer.

**Text**

- The library has no text shaping. Scripts that need it, for example Arabic, do not look correct.
- Text on Wayland and text of the software renderer have no subpixel text. See [fonts.md](fonts.md).

**Components**

- The table does not scroll to the side. If the columns are wider than the table, the last ones are cut.
- The text input has one line. A double click does not select a word, and Ctrl with an arrow key does not move by words.
- The select finds an item by its first letters only while the list is open.
- There is no screen reader support.
- Do not open a dialog and delete its parent in the same callback of this parent. This case is not tested, and it can possibly crash. Use the screen as the parent.

**Themes and motion**

- Empennage does not follow the light or dark setting of the system.
- Empennage reads the setting for reduced motion only in `emp_start`.
- Transitions have some differences from CSS. See [styles.md](styles.md#transitions).

**Renderers**

- A frame on Vulkan can draw approximately 100,000 items. See [renderers.md](renderers.md#limits-of-a-frame).
- While the user changes the size of one window, other Vulkan windows show fewer frames.
- If the Vulkan renderer cannot repair itself after a driver reset, an app with open windows does not change to the software renderer. See [renderers.md](renderers.md#driver-reset).
- A blur behind a widget with round corners also covers the area outside its corners.
