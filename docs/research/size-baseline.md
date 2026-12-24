# Size and speed baseline

Date: 2026-12-24. Commit: `4b81f14`, before the changes of phase 1 of the road map.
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
- These were experiments. The final build keeps the OpenType fonts (`.otf`) and has 2.69 MB. ADR-0007 describes it.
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

**Cause of the Vulkan value:** Empennage reserved two memory blocks of 64 MB for this window. With blocks that start with 16 MB, the same window uses 100 MB, and 32 MB of them are blocks of Empennage. `docs/benchmark.md` has the values of each step.

## Speed

`empennage_benchmark`, 1,153 visible widgets, 1920 x 1080, Vulkan, vertical sync off. The values are medians of the CPU time in ms. Two measurements on the same day, on the same computer:

| Case | Empennage, 3 runs | LVGL, 3 runs | Empennage, 5 runs | LVGL, 5 runs | Target in #1 |
| --- | --- | --- | --- | --- | --- |
| All widgets drawn again | 5.37 | 3.36 | 3.52 | 3.88 | 4 or less |
| Scroll | 5.32 | 3.49 | 3.28 | 3.39 | 4 or less |
| 64 state changes | 5.39 | 5.12 | 5.19 | 3.84 | 4 or less |
| One theme change | 132 | 133 | 119 | 123 | none |
| Until the first image | 831 | 380 | 405 | 363 | none |

- Other programs used the CPU during both measurements, and the noise was up to 90 percent. Thus these values cannot prove a difference between Empennage and plain LVGL. The first measurement alone showed a large difference, and the second one did not.
- #37 needs a quiet reference computer.
- The GPU needs 1.4 ms to 1.6 ms for each frame.

### Why a theme change is slow

A profile with callgrind (Linux, software renderer, 864 labels) shows the cause. It is in LVGL 9.6.1, and plain LVGL has the same delay:

1. Each label that must measure its text adds one callback to the display (`lv_label_mark_need_refr_text`).
2. Each widget that marks its layout sends an event to the display (`lv_obj_mark_layout_as_dirty`). LVGL then goes through the callbacks of all labels.
3. In the first frame, 21,479 such events used 35 percent of all instructions. The work grows with the square of the number of labels.

A change from the light to the dark theme changes only colors. No text gets a new size. Since #55, Empennage draws the window again without these steps. On the same computer, the change needed 3.6 ms in one run, and plain LVGL needed 125 ms. In a second run, other programs used the computer: 6.9 ms, and 182 ms for plain LVGL.
