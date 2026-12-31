# Benchmark

The program `empennage_benchmark` measures Empennage and plain LVGL with the same UI. It runs on Windows and Linux and needs a GPU with Vulkan 1.3.

## Run it

```sh
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target empennage_benchmark
build/windows-msvc/benchmarks/Release/empennage_benchmark
```

On Linux, use the preset `linux-gcc-release`. The program is then `build/linux-gcc-release/benchmarks/empennage_benchmark`.

- Use a release build. A debug build refuses to measure.
- The program opens a window for each run and closes it after some seconds. The window does not take the keyboard focus. Do not minimize it, do not cover it and do not lock the screen.
- Close other programs. They make the runs slower, also if they only use the CPU.
- Programs that draw over other windows, for example OBS Studio, add their own Vulkan code. To turn it off, set the environment variable `VK_LOADER_LAYERS_DISABLE=~implicit~`.

| Option | Meaning |
| --- | --- |
| `--runs <1 to 20>` | Runs of each version of the UI. The default is 5. |
| `--frames <1 to 1000>` | Frames of each case in one run. The default is 200. |
| `--store <file>` | Writes the result to a file |
| `--compare <file>` | Compares with a stored result. The exit code is 2 after a regression. |

## Find a regression

A stored result is valid only for the computer that made it. Thus the repo contains none, and git ignores the folder `benchmark-results`.

1. Build the old version and store its result:

   ```sh
   cmake -E make_directory benchmark-results
   build/windows-msvc/benchmarks/Release/empennage_benchmark --store benchmark-results/baseline.txt
   ```

2. Build the new version and compare:

   ```sh
   build/windows-msvc/benchmarks/Release/empennage_benchmark --compare benchmark-results/baseline.txt
   ```

The comparison stops with an error if the CPU, the GPU, the size of the window or the present mode is different. It shows each other difference, for example a new driver.

The comparison accepts a stored result of an older version. It ignores each value that only one of the two results has.

The comparison checks the CPU time and the GPU time of a frame, the startup time, the memory, and the time for new buttons. The other values only show where the time goes, for example the parts of the startup time. Only a value of Empennage is a regression. If plain LVGL is also slower, the cause can be the computer, the renderer or LVGL.

### The limit

Other programs can only make a run slower. Thus the best run changes less than the median of all runs, and the comparison uses the best run.

The **noise** is the difference between the slowest and the fastest run, without the run that is the most different. The **limit** is two times the larger noise of the two results, but not less than 5 percent. An increase of 0.01 ms or 0.01 MB is never a regression, because the clock has steps.

This rule comes from a test with 40 runs of each version on one computer, while other programs used the CPU for a part of the time. We divided the runs of Empennage into eight groups of five and compared each group with each other group. No comparison reported a regression. With one times the noise as the limit, 13 percent of the comparisons did.

If a value is larger than 5 percent but smaller than the limit, the report marks it as **uncertain**. The noise is then too large for a decision. Measure again with fewer programs or more runs.

## What it measures

**UI:** a page with 144 cards in a window of 1920 x 1080 logical pixels. 96 cards are visible, with 1,153 widgets: boxes, labels and buttons. With a display scale above 1, the window has more pixels. The report names its size.

**Two versions:** `scene_empennage.c` uses styles and components of Empennage. `scene_lvgl.c` uses only LVGL: shared styles, no local styles, no LVGL theme, and transitions of LVGL. The test `benchmark_scene` proves that all widgets have the same positions and that the images are equal, also with states and in the dark theme.

Both versions use the event loop, the fonts and the Vulkan renderer of Empennage. Thus the difference is the cost of the styles and the components. It is not a comparison with a different renderer of LVGL. All text is grayscale.

| Case | Change in each frame |
| --- | --- |
| Steady UI, no change | Nothing. The value is the CPU time of one step of the event loop, and no frame occurs. |
| Steady UI, all widgets | Nothing, but all widgets are drawn again |
| Scroll | The page moves by 8 pixels. |
| New theme | Light to dark, or dark to light. This case has one tenth of the frames, because it is slow. |
| State changes | 32 buttons get the hover state, and 32 buttons lose it. Their transitions run at the same time. |

| Value | Meaning |
| --- | --- |
| Frames in one second | From the median and from the 99th percentile of the time of a frame. Vertical sync is off. |
| Frame | The full time of a frame, with all waits |
| CPU, UI thread | The time that the CPU worked for the UI thread. The next five values are its parts. |
| Calls of the app, styles | The app changes the UI: the style module, and LVGL updates the styles of the widgets |
| Events and transitions | The event loop and all timers |
| Layout | LVGL calculates the positions |
| Record the frame | LVGL makes the draw tasks, and the renderer writes them into a command buffer |
| Vulkan driver | The calls that submit, present and wait |
| CPU, all threads | Also the threads of the driver |
| GPU | From two timestamps in each command buffer. It includes the copy to the window. |
| Until the first image | From the start of `main` until the GPU completed the first image. The time that the system needs to load the program is not included. |
| Private memory | The memory that only this process uses. On Windows, it includes memory of the driver. |
| 1000 new buttons | The CPU time to create them, and to calculate their first layout |

### The parts of the startup time

The report has four steps between the start of `main` and the first image. Two of them have parts:

| Step or part | From | Until |
| --- | --- | --- |
| **Start of the library** | The start of `main` | The end of `emp_start` |
| SDL3 | `SDL_InitSubSystem` | Its end |
| LVGL and fonts | The end of SDL3 | The first call of a Vulkan function. FreeType then knows the Inter font. |
| Vulkan device | The first call of a Vulkan function | The end of `vkCreateDevice`. The system also loads the driver of the GPU. |
| Pipelines | | The sum of all calls that make shaders, layouts and pipelines during `emp_start` |
| Other parts | | The rest: before SDL3, and after the device without the pipelines, for example the memory of the GPU, the styles and the theme |
| **Window** | The end of `emp_start` | The window is open. |
| **New widgets** | The window is open. | The page exists. The styles select their fonts here. |
| **First image** | The page exists. | The GPU completed the image. |
| First layout | The page exists. | LVGL calculated all positions. |
| First frame | The end of the first layout | The call that gives the image to the window. It includes the images of the letters and the work of the driver for the first draw. |
| Image on the screen | The call that gives the image to the window | The GPU completed the image. |

- All values are the time on a clock, not the CPU time.
- In one run, the parts of a step are always equal to the step. But each row shows the median of its own values. If other programs make a different part slow in each run, the sum of the medians is different. The report says so if the difference is more than 5 percent. Then close other programs or use more runs.
- The row "Pipelines" has only the pipeline of the boxes. The first frame that needs a different pipeline makes it after `emp_start`, thus its time is a part of the first frame.
- The benchmark starts SDL3 itself, directly before `emp_start`. The work and the full time are the same.
- Without the Vulkan library of the benchmark (see "GPU time" below), only the parts SDL3 and first layout are available.

### How it measures

- Each time is the median and the 99th percentile of the frames of all runs.
- Each run is a new process, and the two versions take turns.
- LVGL gets a clock that moves by 16 ms in each frame. Thus each run draws the same images.
- The program ignores the mouse and the keyboard.

**GPU time:** `vulkan_timer.c` is a small Vulkan library next to the program. It gives all calls to the library of the system, writes the timestamps and measures the calls. It also keeps the times of the first call, the device, the pipelines and the first image. Thus the renderer has no code for the benchmark. If the library is missing, or if the GPU has no timestamps, the report shows "not available" for these values.

**Present mode:** the program asks for `EMP_PRESENT_IMMEDIATE`, and the report names the active mode. If the system has only vertical sync, the program stops with an error.

**Privacy:** the report and the stored result name the CPU, the GPU, the driver, the system and the versions. They do not contain the name of the computer or of the user, or a path.

## Memory of the driver and of Empennage

The program `empennage_memory` writes the private memory after each step of a start. One process can measure only one mode:

```sh
cmake --build --preset windows-msvc-release --target empennage_memory
build/windows-msvc/benchmarks/Release/empennage_memory driver
build/windows-msvc/benchmarks/Release/empennage_memory vulkan
build/windows-msvc/benchmarks/Release/empennage_memory software
```

- `driver` uses Vulkan without Empennage. It stops after the device, thus the memory for a window is not included.
- `vulkan` and `software` show a window with one button. The last line is the GPU memory that Empennage reserved with `vkAllocateMemory`.

Result on 2026-12-24 with an AMD Radeon PRO W6800 (driver 26.Q3), Windows build 26300, in MB:

| Step | Only the driver | Vulkan renderer | Software renderer |
| --- | --- | --- | --- |
| Start of the program | | 2.2 | 2.2 |
| Vulkan device or `emp_start` | 20.3 to 29.5 | 24.2 | 4.9 |
| Window | | 41.8 | 5.9 |
| First images with a button | | 99.7 | 8.4 |
| Part that Empennage reserved | | 32.0 | 0 |

- With Vulkan, the driver thus needs most of the memory. Other drivers can have very different values.
- Before this measurement, the first block of each memory type had 64 MB, and the same window used 196 MB. Now the first block has 16 MB, and each next one has twice the size, up to 64 MB. With a first block of 4 MB, the window used 84 MB, but a steady frame on a slow GPU sometimes reserved a new block.
- For a small app, `EMP_RENDERER_SOFTWARE` uses one tenth of the memory. `docs/renderers.md` has a table that helps to choose.

### The limit in CI

With `--limit <MB>`, the modes `vulkan` and `software` compare the memory of the step "First images with a button" with a limit. Above it, the exit code is 2. CI does this in two release jobs with the software renderer:

| System | Result | Limit in CI |
| --- | --- | --- |
| Windows | 8.0 MB in CI on 2026-12-30 | 9 MB |
| Linux with X11 | 7.4 MB in CI on 2026-12-30 | 9 MB |
| Linux with Wayland | 6.5 MB in a container of Ubuntu 24.04 on 2026-12-31 | 12 MB |

- The limits are in `.github/workflows/ci.yml`. If a value is above its limit, find the cause first. Increase a limit only for a feature that each app needs, and give the reason in the commit. Decrease it after a change that uses less memory.
- On Linux, the value does not include shared memory, for example the image that a window shares with the X server or with the Wayland compositor.
- With OpenGL, the same window on Wayland used 43 MB (#66). ADR-0014 has the details.

## CI

CI builds the program and runs its tests, but it does not measure the time. A computer of CI has no GPU, and `EMP_RENDERER_VULKAN` refuses a Vulkan driver that draws with the CPU. The tests have the label `benchmark`:

| Test | What it proves |
| --- | --- |
| `benchmark_scene` | The two versions look equal and have more than 1,000 visible widgets. |
| `benchmark_cases` | Each case draws its frames and gives all values. |
| `benchmark_report` | The parts of the startup time are complete, the report says if their medians are not, and the comparison accepts an older result. |
| `benchmark_results` | The median, the noise, the limit and the result file are correct. |
| `benchmark_vulkan_timer_vulkan` | The Vulkan library measures each frame and the parts of the start, and the validation layers report no error. |
| `benchmark_memory_limit` | `empennage_memory` returns an error above its limit, and refuses a wrong limit. |
| `benchmark_program` | The program starts. |
