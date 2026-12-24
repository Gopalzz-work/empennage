# Handoff

2026-12-24, branch `main` after the merge of #56

## Done

- `docs/roadmap.md` has the plan from release 1.0 to 2.0, and `docs/research` has its sources. The maintainer accepted the claim and the order of the phases.
- Phase 1, all tasks that need no person: #48 to #54 are merged (#56). All CI jobs passed, except "Newest LVGL code".
- The workflow "Release" made correct files in a run by hand. The draft release and the build provenance need a tag, thus nobody has tested them.
- A theme change with only new colors needs 4 ms to 7 ms of CPU time, not 109 ms to 126 ms (#55). Nobody has measured it on the reference computer of #37.
- Private vulnerability reports are on in the settings of the repo.
- The first example has 2.69 MB, not 4.47 MB (MSVC). A window with one button uses 100 MB of private memory with Vulkan, not 196 MB.

## In progress

- Nothing.

## Next

1. Try the gallery by hand on Windows, with mouse, keyboard and F12.
2. Work on the tickets for a person: #37 (reference computer), #39 (Raspberry Pi), #40 (pilot app), then #41 (release 1.0).
3. After 1.0, start phase 2 of the road map. Its task 2.5 (#55, faster theme change) is complete.

## Gotchas

- The CI job "Newest LVGL code" always fails, because Empennage does not support LVGL 10. It does not block a merge. `docs/modules.md` names the files that must change.
- CI uses Visual Studio 2022. It gives warnings that a newer compiler does not give, for example for a bit field that becomes a `bool`.
- LVGL 9.6.1 does not survive each failed allocation. A test without memory must let only the necessary allocation fail, as `src/component/tests/test_dialog_callbacks.c` does.
- SDL3 ignored mouse messages from a different program (`PostMessage`), thus a script could not click in the gallery.
- Some Vulkan tests depend on the load of the GPU. If one fails, run it alone before you look for an error.

- One run of the benchmark on a busy computer proves nothing: two runs on one day gave 5.4 ms and 3.5 ms for the same case.
- SDL 3.4.22 can show the software renderer on Wayland only with its render module. ADR-0007 describes this.
- The number of upload buffers depends on the speed of the GPU. Test a change of `src/gpu/emp_gpu_memory.c` many times with a busy CPU: `gpu_memory_vulkan` passed 4 CI runs with an error that 6 of 20 runs under load showed.
- CMake 3.28 gives an error for a regular expression that can match an empty text. A newer CMake does not. Test scripts with both.

## Unverified

- The gallery by hand, a real driver reset, NVIDIA and Intel GPUs. On Windows, Vulkan ran only on one AMD GPU.
- Two monitors with different scales, a real touch screen, Wayland, MinGW and Linux ARM64.
