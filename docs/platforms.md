# Platforms, tests and known limits

The table in the [README](../README.md#platforms) names the systems and the compilers. This page describes what the tests do not prove, and what Empennage cannot do yet. [testing.md](testing.md) lists each test with a window.

## Not tested

- **Vulkan on real GPUs:** CI has no GPU. It uses the software driver of Mesa on Linux. The Vulkan renderer was also tested on one Windows computer with an AMD GPU. There is no test result for a GPU of NVIDIA or Intel.
- **A real reset of the GPU driver:** the tests return the errors of a reset from a Vulkan library for tests. [testing.md](testing.md#tests-of-errors-and-a-driver-reset) has a manual test with a real one.
- **Parts of Wayland:** CI opens windows with the software renderer in the compositor labwc, at a display scale of 1, 1.5 and 2. It does not test the Vulkan renderer on Wayland, GNOME, KDE Plasma, the clipboard with a different program, input from the compositor, or a change of the scale while a window is open.
- **MinGW-w64:** the repo has presets for GCC and Clang on Windows, but no CI job uses them.
- **Real devices:** the tests send the events of a mouse, a touch screen and a keyboard. They do not use the devices.
- **Several monitors:** monitors with different scales or frequencies have a manual test in [testing.md](testing.md#test-with-two-monitors).
- **32-bit processors**
- **Linux ARM64 on a real device:** CI builds the library for ARM64 and runs the tests with the software renderer. See "Raspberry Pi".

## Raspberry Pi

Nobody tested Empennage on a Raspberry Pi yet (#39). These facts come from the documents of Mesa and Raspberry Pi:

- The Vulkan renderer needs **Mesa 24.3 or later** on a Raspberry Pi 4 or 5. The [release notes of Mesa 24.3](https://docs.mesa3d.org/relnotes/24.3.0.html) name Vulkan 1.3 for the driver `v3dv`.
- Raspberry Pi OS "Trixie" has [Mesa 25.0.7](https://archive.fosdem.org/2026/schedule/event/BMFQSE-raspberry-pi-gpu-drivers-from-bookworm-to-trixie/). If the driver has no Vulkan 1.3, `EMP_RENDERER_AUTO` uses the software renderer.

## Known limits

**Build**

- MinGW: the first configure step can take more than 5 minutes.
- Only LVGL 9.6.1 is tested. The development version of LVGL after it does not compile with the Vulkan renderer.

**Windows**

- Empennage has no function for the name or the icon of the app in the taskbar. The taskbar shows the title of the window, but the system uses the name of the program file for the app, for example `example_gallery`. Version 1.2 plans to remove this limit (#122).
- Wayland does not let an app select or read the position of a window, or keep it above others. `emp_window_set_position` and `emp_window_position` return `EMP_ERROR_NOT_SUPPORTED`. `emp_window_open` ignores the position and `always_on_top`, and the log has a warning.
- On X11, the window manager can ignore the position, the missing border and `always_on_top`.
- The user cannot move a window without a border with the mouse. The app can move it with `emp_window_set_position`.

**Mouse and keyboard**

- A right click and a middle click have no effect. Only the left button and the wheel work. Version 1.2 plans to remove this limit (#117).
- Shortcuts with a letter, for example Ctrl+S, do not reach the app. The exceptions are Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A. The focused widget also gets F1 to F12. `empennage/key.h` lists the keys. Version 1.2 plans to remove this limit (#119).

**Text**

- The library has no text shaping. Scripts that need it, for example Arabic, do not look correct.
- Text on Wayland and text of the software renderer have no subpixel text. See [fonts.md](fonts.md).

**Components**

- The table does not scroll to the side. If the columns are wider than the table, the last ones are cut.
- The text input has one line. A double click does not select a word, and Ctrl with an arrow key does not move by words.
- The select finds an item by its first letters only while the list is open.
- There is no screen reader support.

**Plain LVGL widgets**

- A plain LVGL widget with a fixed size or a bitmap font does not follow the display scale. See [display-scale.md](display-scale.md).

**Themes and motion**

- Empennage does not follow the light or dark setting of the system.
- Empennage reads the setting for reduced motion only in `emp_start`.
- Transitions have some differences from CSS. See [styles.md](styles.md#transitions).

**Renderers**

- A frame on Vulkan can draw approximately 100,000 items. See [renderers.md](renderers.md#limits-of-a-frame).
- While the user changes the size of one window, other Vulkan windows show fewer frames.
- If the Vulkan renderer cannot repair itself after a driver reset, an app with open windows does not change to the software renderer. See [renderers.md](renderers.md#driver-reset).
