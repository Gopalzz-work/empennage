# Handoff

2026-12-24, branch `main` at `4b81f14`

## Done

- All 39 tickets with the label `ready-for-agent` of the spec #1 are merged (#45) and closed.
- Three crashes are corrected: `src/component/emp_overlay.c`, `src/style/emp_style_callback.c`, `src/draw/emp_widget_use.c`.
- CI also runs on pushes to `main` (#46), and `src/platform/tests/test_real_clipboard.c` waits for a slow computer (#47).
- The README example builds with Empennage from `main` on Windows.

## In progress

- Nothing in the code. The documents of the last session are not committed: `CHANGELOG.md`, `CLAUDE.md`, `docs/HANDOFF.md`, `docs/styles.md` and ADR-0006.

## Next

1. Try the gallery by hand on Windows, with mouse, keyboard and F12.
2. Work on the tickets for a person: #37 (performance target), #39 (Raspberry Pi), #40 (pilot app), then #41 (release 1.0).
3. Remove `feat/empennage-1.0` from `.github/workflows/ci.yml` and `docs/build.md`. The branch does not exist any more.

## Gotchas

- The CI job "Newest LVGL code" always fails, because Empennage does not support LVGL 10. It does not block a merge. `docs/modules.md` names the files that must change.
- CI uses Visual Studio 2022. It gives warnings that a newer compiler does not give, for example for a bit field that becomes a `bool`.
- LVGL 9.6.1 does not survive each failed allocation. A test without memory must let only the necessary allocation fail, as `src/component/tests/test_dialog_callbacks.c` does.
- SDL3 ignored mouse messages from a different program (`PostMessage`), thus a script could not click in the gallery.
- Some Vulkan tests depend on the load of the GPU. If one fails, run it alone before you look for an error.

## Unverified

- The gallery by hand, a real driver reset, NVIDIA and Intel GPUs. On Windows, Vulkan ran only on one AMD GPU.
- Two monitors with different scales, a real touch screen, Wayland, MinGW and Linux ARM64.
