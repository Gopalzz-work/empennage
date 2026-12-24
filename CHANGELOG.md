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

### Changed

- The memory rule of the spec (#1): Empennage code allocates nothing in a steady frame. LVGL can allocate short blocks in a frame that draws, but the memory in use does not grow.

### Fixed

- A dialog or an open list learns that its parent was deleted, also if there was no memory for the callback.
- An app can apply the first style of a widget and delete the widget in the same event.
- An app can remove the last style of a widget in an event of this widget.
