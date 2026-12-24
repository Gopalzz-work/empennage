# Handoff

2026-12-24, branch `ticket/small-baseline`, made from `main` at `4b81f14`

## Done

- `docs/roadmap.md` has the plan from release 1.0 to 2.0, and `docs/research` has its sources. The maintainer accepted the claim and the order of the phases.
- Phase 1, all tasks that need no person: #48 to #54. The commits close them after the merge.
- The first example has 2.69 MB, not 4.47 MB (MSVC). A window with one button uses 84 MB of private memory with Vulkan, not 196 MB.

## In progress

- The branch is not pushed and not merged. The maintainer selects the next step.

## Next

1. Push the branch and look at CI. Visual Studio 2022, the new job "Fuzz tests" and the size check have not run on GitHub.
2. Turn on private vulnerability reports in the settings of the repo. `SECURITY.md` uses them.
3. Start the workflow "Release" by hand one time. Without a tag, it makes the files and no release.
4. Try the gallery by hand on Windows, with mouse, keyboard and F12.
5. Work on the tickets for a person: #37 (reference computer), #39 (Raspberry Pi), #40 (pilot app), then #41 (release 1.0).
6. After 1.0, start phase 2 with #55 (faster theme change).

## Gotchas

- The CI job "Newest LVGL code" always fails, because Empennage does not support LVGL 10. It does not block a merge. `docs/modules.md` names the files that must change.
- CI uses Visual Studio 2022. It gives warnings that a newer compiler does not give, for example for a bit field that becomes a `bool`.
- LVGL 9.6.1 does not survive each failed allocation. A test without memory must let only the necessary allocation fail, as `src/component/tests/test_dialog_callbacks.c` does.
- SDL3 ignored mouse messages from a different program (`PostMessage`), thus a script could not click in the gallery.
- Some Vulkan tests depend on the load of the GPU. If one fails, run it alone before you look for an error.

- One run of the benchmark on a busy computer proves nothing: two runs on one day gave 5.4 ms and 3.5 ms for the same case.
- SDL 3.4.22 can show the software renderer on Wayland only with its render module. ADR-0007 describes this.
- CMake 3.28 gives an error for a regular expression that can match an empty text. A newer CMake does not. Test scripts with both.

## Unverified

- The gallery by hand, a real driver reset, NVIDIA and Intel GPUs. On Windows, Vulkan ran only on one AMD GPU.
- Two monitors with different scales, a real touch screen, Wayland, MinGW and Linux ARM64.
