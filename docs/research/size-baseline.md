# Size and speed baseline

Date: 2026-12-24. Commit: `4b81f14`.
Question: What does Empennage cost today, and what causes the cost?

All values come from one Windows computer: Intel Core i9-10850K, AMD Radeon PRO W6800, Windows build 26300, MSVC 19.52, Release. Other programs ran at the same time. Linux, NVIDIA and Intel GPUs are not measured.

## Program size

The program is `examples/fetch_content`, a window with one button. It links the dependencies statically and the C runtime dynamically.

| Step (each step includes the steps before it) | Size of `hello.exe` | Status |
| --- | --- | --- |
| Start value, default CMake flags | 4.47 MB | Measured |
| `/O1 /Ob2 /Gy /Gw`, `/OPT:REF /OPT:ICF`, `SDL_RENDER=OFF`, 5 FreeType modules only | 3.46 MB | Measured |
| SDL3 without its jump table (`SDL_DYNAMIC_API 0`) | 2.91 MB | Measured |
| Inter with Latin characters only, 318 KB, not 880 KB | approximately 2.3 MB | Calculated, not built |
| No font in the program | approximately 2.0 MB | Calculated, not built |

- MB in this table is 1,000,000 bytes. In all other tables, KB is 1,024 bytes and MB is 1,048,576 bytes.
- The 2.91 MB program started, opened its window and stopped with exit code 0, with both renderers. The tests of the repo did not run with this build.
- Link-time code generation (`/GL /LTCG`) gave 3.56 MB, thus more than the same build without it (3.46 MB).

### What fills the start value

The values come from the link map. They include `.bss`, which is not in the file.

| Part | KB | Largest causes |
| --- | --- | --- |
| SDL3 | 1,805 | Render drivers, GPU, gamepad, audio and YUV code. Most of it is off in CMake. |
| Empennage | 1,566 | The font Inter: 859 KB. A static table of images: 288 KB of `.bss`. |
| FreeType | 598 | Type 1, CFF, PCF, BDF and other formats that Inter does not need |
| LVGL | 503 | The software renderer and the default theme |
| mimalloc | 207 | |

**Cause of the unused SDL3 code:** `SDL_dynapi.c` has a table with the address of each public SDL3 function. The linker then keeps all of them. Without the table, SDL3 decreased from 1,355 KB to 857 KB. SDL3 does not permit this setting on the command line, and its header recommends to keep the table. Without the table, a user cannot replace the SDL3 in the program with a newer one.

## Memory and idle cost

The same program, 4 seconds after its window opened:

| Value | Vulkan renderer | Software renderer |
| --- | --- | --- |
| Private memory | 196 MB to 213 MB | 8.4 MB |
| Working set | 83 MB to 115 MB | 19 MB to 20 MB |
| Threads | 17 | 8 |
| CPU time to start | 188 ms to 547 ms | 47 ms to 63 ms |
| CPU time in 5 s to 10 s without input | 0 ms (the clock has steps of approximately 16 ms) | 0 ms |

**Not known:** how much of the Vulkan memory belongs to the GPU driver, and how much to Empennage. A program that only creates a Vulkan device must give this value.

## Speed

`empennage_benchmark --runs 3`, 1,153 visible widgets, 1920 x 1080, Vulkan, vertical sync off. The values are medians.

| Case | Empennage | Plain LVGL | Target in #1 |
| --- | --- | --- | --- |
| CPU for each frame, all widgets drawn again | 5.37 ms | 3.36 ms | 4 ms or less |
| CPU for each frame, scroll | 5.32 ms | 3.49 ms | 4 ms or less |
| CPU for each frame, 64 state changes | 5.39 ms | 5.12 ms | 4 ms or less |
| CPU for one theme change | 132 ms | 133 ms | none |
| GPU for each frame | 1.4 ms to 1.5 ms | 1.4 ms to 1.5 ms | none |
| Until the first image | 831 ms | 380 ms | none |
| Create 1000 buttons | 87 ms | 74 ms | none |

- Empennage gives 170 frames per second or more in the first two cases, thus it meets the target of 60. It does not meet the target of 4 ms in this measurement.
- More than 90 percent of the difference to plain LVGL is in "record the frame" (4.95 ms and 3.03 ms).
- The noise is high: 13 percent and 26 percent in the first case, and 66 percent for the first image. Repeat the measurement on the reference computer of #37 before you use these values for a decision.
