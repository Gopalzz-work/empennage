# Handoff

2026-12-26, branch `main` after #62

## Done

- `docs/roadmap.md` has the plan from release 1.0 to 2.0 and for the desktop, and `docs/research` has its sources. The maintainer accepted the claim. On 2026-12-26, the maintainer also accepted the new order of the versions.
- Version 1.1 has its spec (#63) and its tickets (#64 to #97).
- Phase 1, all tasks that need no person: #48 to #54 are merged (#56).
- Task 2.5 of phase 2: a theme with only new colors needs no layout (#55, merged with #57). It needs 4 ms to 7 ms of CPU time, not 109 ms to 126 ms. The code is in `src/style/emp_style_tokens.c` and `src/style/emp_style_refresh.c`.
- CI on `main` passed after #57, except the optional job "Newest LVGL code".
- The maintainer accepted ADR-0006 and ADR-0008 on 2026-12-25.
- Private vulnerability reports are on in the settings of the repo.
- An MCP server for coding agents (`docs/mcp.md`), for a release after 1.0. The tools (#59) and the connection (#60) are merged. `docs/plans/2026-12-25-mcp-server.md` has the plan.
- The maintainer did the manual check of the MCP server on Windows with Claude Code and the gallery on 2026-12-26. All four steps of the example in the spec worked.
- A click of the inspector on the text of a button selects the button, not the text (#61).
- CI has caches, runs 4 tests at the same time, and does not test the same tree two times (#62). `docs/build.md` describes it.

## In progress

Nothing.

## Next

1. Try the gallery by hand on Windows, with mouse, keyboard and F12.
2. Do the manual check of the MCP server on Linux: the four steps of the example in `docs/specs/2026-12-25-mcp-server.md`.
3. Work on the tickets for a person: #37 (reference computer, also measure the theme change), #39 (Raspberry Pi: CI builds and tests ARM64, only the checks on a real device are open), #40 (pilot app).
4. Then publish release 1.0 (#41). After it, continue with phase 2 of the road map, version 1.1. The first ticket is #64. #93 waits for the decision in #90, and #70 also needs a decision of the maintainer.

## Gotchas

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

## Unverified

- The MCP server with a real coding agent on Linux. A test client worked with it there.
- The theme change on the reference computer of #37. The draft release and the build provenance of the workflow "Release" need a tag.
- The gallery by hand, a real driver reset, NVIDIA and Intel GPUs. On Windows, Vulkan ran only on one AMD GPU.
- Two monitors with different scales, a real touch screen, Wayland, MinGW and a real Linux ARM64 device.
