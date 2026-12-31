# Handoff

2026-12-31, branch `main` after #113

## Done
- A window can have no border and a position, and can stay above others (#109, merged with #111). The pilot app needed it.
- The check for SDL2 compiles with an LVGL without `LV_USE_DRAW_SDL` (#112).
- `LV_USE_FLOAT` of LVGL is 1 (#110, merged with #113). The maintainer accepted this on 2026-12-31.
- Preparation of release 1.0 (#41): the changelog, the license list, the SBOM and the style table were compared with the code. `examples/fetch_content` was built from a new clone of `main`, with downloads: on Windows with MSVC, and in a new container of Ubuntu 24.04. Both programs opened a window. A test from the tag is still necessary.
- The pilot app (#40) uses Empennage on Windows. The maintainer did not accept it yet.
- An LVGL with SDL2 code stops the build (#99, merged with #101): `src/core/emp_lvgl_memory.c`, `docs/build.md`. `emp_add_compile_error_test` can now also test an `#error` of a module.
- `docs/display-scale.md` tells an app with plain LVGL widgets how to follow the display scale (#100, merged with #102). `src/platform/tests/test_plain_widget_scale.c` runs its example.
- ADR-0010 and ADR-0011 have the two decisions. The maintainer accepted them on 2026-12-30.
- The wheel and a finger scroll a page of the gallery at each position, not only above a component (`examples/gallery/gallery.c`, test `gallery_scroll`). The maintainer found the error by hand on Windows, and confirmed the fix on 2026-12-30.
- The maintainer tried the gallery by hand on Windows on 2026-12-30, at a scale of 100%: mouse, keyboard, F12, themes and text input work.
- The reference computer of #37 is the computer of the maintainer: Intel Core i9-10850K, AMD Radeon PRO W6800, 64 GB. Nobody has measured on it without other programs yet.
- The maintainer did the manual check of the MCP server on Linux on 2026-12-30. The four steps of the example in the spec worked. The gallery and `empennage_mcp` ran in Ubuntu 26.04 in WSL, and Claude Code ran on Windows and started the program with `wsl.exe`.
- #65 is complete on the branch `ticket/memory-limit`, and #64 on `ticket/wayland-ci`. Both wait for release 1.0 and have no review yet.
- Before: phase 1 of `docs/roadmap.md`, the MCP server (`docs/mcp.md`), the faster theme change, the faster CI and the CI job for ARM64 (#98).
- `docs/roadmap.md` has the new order of the versions, which the maintainer accepted on 2026-12-26 (#103). #63 is the spec of version 1.1, and #64 to #97 are its tickets.
- The maintainer decided #90 and #70 on 2026-12-30. An agent can click and type only if the app allows it (ADR-0012, for #93), and Vulkan stays the default renderer.

## In progress
Nothing.

## Next
1. A person: try the gallery on a monitor above 100%, and the workaround of `docs/display-scale.md`.
2. A person: #37 (close all other programs and run `empennage_benchmark --runs 10`, also for the theme change), #39 (only the checks on a real Raspberry Pi) and #40 (pilot app).
3. Then publish release 1.0 (#41). After it, review and merge `ticket/memory-limit` (#65) and `ticket/wayland-ci` (#64), then start #66.

## Gotchas
- `platform_event_loop` measures the speed of an animation. It failed one time in a full Debug run on 2026-12-31 and passed 10 of 10 runs alone.
- The computers of CI have `make`, but a new Ubuntu does not. CI thus cannot find an error in the list of packages.
- "Newest LVGL code" always fails, because Empennage does not support LVGL 10. `docs/modules.md` names the files that must change.
- CI uses Visual Studio 2022. It gives warnings that a newer compiler does not give, for example for a bit field that becomes a `bool`.
- LVGL 9.6.1 does not survive each failed allocation. A test without memory must let only the necessary allocation fail, as `src/component/tests/test_dialog_callbacks.c` does.
- SDL3 ignored mouse messages from a different program (`PostMessage`), thus a script could not click in the gallery.
- Some Vulkan tests depend on the load of the GPU. Test a change of `src/gpu/emp_gpu_memory.c` many times with a busy CPU: 4 CI runs passed with an error that 6 of 20 runs under load showed.
- One benchmark run proves nothing. Compare with plain LVGL in the same run: a busy computer changed its theme time from 125 ms to 182 ms.
- A client can connect between `bind` and `listen` of a new socket, and the system refuses it. `emp_local_socket_connect` tries again. The error came only under load.
- `empennage_mcp` stays open while a coding agent runs. On Windows, the next build then cannot replace it. Use a copy outside of the build folder.
- Only a run on `main` fills the compiler cache of CI. A test that measures time needs the word `ALONE` in its `emp_add_test` entry.
- `empennage_benchmark` stops with "could not show each frame" on Windows if another window covers it fully, for example a maximized one.
- CMake 3.28 gives an error for a regular expression that can match an empty text. A newer CMake does not.
- `platform_vulkan_reset_windows_vulkan` failed in 1 of 4 full runs on 2026-12-30, and passed 10 of 10 runs alone. The cause is not known, and it has no ticket.

## Unverified
- The workaround for the display scale on Windows, and plain widgets on a real scaled monitor.
- The MCP server with a coding agent that runs on Linux itself, and on a Linux desktop without WSL.
- The theme change on the reference computer of #37. The draft release and the build provenance of the workflow "Release" need a tag.
- A real driver reset, NVIDIA and Intel GPUs. On Windows, Vulkan ran only on one AMD GPU.
- Two monitors with different scales, a real touch screen, Wayland, MinGW and a real Linux ARM64 device.
