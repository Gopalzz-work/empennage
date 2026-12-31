# Handoff

2026-12-31, branch `integration/1.1`. It has version 1.1 (#63) and waits for release 1.0. `main` has the code for version 1.0.

## Done
- A window can have no border and a position, and can stay above others (#109, #111): `src/platform/emp_sdl_window.c`, `src/platform/tests/test_window_options.c`.
- The check for SDL2 compiles with an LVGL without `LV_USE_DRAW_SDL` (#112): `src/core/emp_lvgl_memory.c`.
- `LV_USE_FLOAT` of LVGL is 1 (#110, #113): `config/lv_conf.h`, `docs/build.md`. ADR-0013 has the reasons. The maintainer accepted it on 2026-12-31.
- Preparation of release 1.0 (#41, #114): changelog, `THIRD_PARTY.md`, SBOM and the package command for a new Ubuntu. `examples/fetch_content` was built from a new clone of `main` on Windows and in a new container of Ubuntu 24.04, and both programs started.
- Version 1.1: all 24 tickets for an agent (#64 to #74, #81 to #88, #91 to #95), and a code review with its corrections. The section "1.1.0" of `CHANGELOG.md` lists the changes.

## In progress
- #40: the pilot app uses Empennage on Windows. The maintainer did not accept it yet.
- `integration/1.1` is complete, but its new CI jobs did not run on GitHub yet.

## Next
1. A person: #37. Close all other programs and run `empennage_benchmark --runs 10`, also for the theme change. The reference computer is that of the maintainer (Intel Core i9-10850K, AMD Radeon PRO W6800, 64 GB).
2. A person: #40, and #39 on a real Raspberry Pi. The maintainer has not decided if 1.0 can come without #39.
3. Release 1.0 (#41) with the steps in `docs/versioning.md`. Then merge `integration/1.1`.
4. A person, for 1.1: #76 (the repo for the comparison, it blocks #77 to #80), #75 (measure the start), #89 and #96 (trials with a real coding agent), then #97.

## Gotchas
- "Newest LVGL code" always fails, because Empennage does not support LVGL 10. `docs/modules.md` names the files that must change.
- The computers of CI have `make`, but a new Ubuntu does not. CI thus cannot find an error in the list of packages.
- CI uses Visual Studio 2022. It gives warnings that a newer compiler does not give. CMake 3.28 gives an error for a regular expression that can match an empty text.
- Two tests fail at times, and each passed 10 of 10 runs alone: `platform_event_loop` (measures time) and `platform_vulkan_reset_windows_vulkan` (cause not known). They have no ticket.
- Some Vulkan tests depend on the load of the GPU. Test a change of `src/gpu/emp_gpu_memory.c` many times with a busy CPU.
- LVGL 9.6.1 does not survive each failed allocation. See `src/component/tests/test_dialog_callbacks.c`.
- SDL3 ignored mouse and key messages from a different program (`PostMessage`). A script can close a window, but it cannot click.
- One benchmark run proves nothing. `empennage_benchmark` stops if another window covers it fully.
- `empennage_mcp` stays open while a coding agent runs. On Windows, the next build then cannot replace it.
- A test that measures time needs the word `ALONE` in its `emp_add_test` entry.
- LVGL 9.6.1 keeps an invalid pointer if an app deletes the widget below the mouse in its own `LV_EVENT_HOVER_OVER` callback. The app can then crash. Nobody corrected this.
- The pipelines needed only 1.3 ms of the start in one noisy measurement, and the first frame 300 ms (#71). #75 must find the slow part.
- `docs/api-guide.md` has a limit of 30,000 bytes, and it is almost full.

## Unverified
- The gain in start time of #72 to #74. GNOME and KDE Plasma with the shared memory of #66. Ctrl+Space in a real window on Windows.
- A monitor above 100%, two monitors with different scales, a real touch screen, MinGW and a real Linux ARM64 device.
- A real driver reset, NVIDIA and Intel GPUs. On Windows, Vulkan ran only on one AMD GPU.
- The MCP server with a coding agent that runs on Linux itself. The workflow "Release", which needs a tag.
