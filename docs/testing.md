# Tests

A test is a program with a windowless app. It creates widgets with the public API, sends input, runs frames with a fake clock, and checks the result. `empennage/testkit.h` has all functions, and its comments are the contract.

## Test an app

`examples/app_with_test` is a small app with one test and one golden image. Copy its structure: `ui.c` makes the widgets, `main.c` shows them in a window, and `test_ui.c` tests them without a window. This is the main part of the test:

<!-- code: part of examples/app_with_test/test_ui.c -->
```c
    emp_check(emp_test_click(button) == EMP_OK && emp_test_run(1000) == EMP_OK, "the user clicks the button");
    emp_check(strcmp(emp_accessibility_name(label), "Saved") == 0, "the label has the new text");
    emp_check_image("saved");
```

The test gets the widgets by their role and their name, because `ui.c` made them:

<!-- code: part of examples/app_with_test/test_ui.c -->
```c
    lv_obj_t *label = emp_test_find(emp_test_screen(), EMP_ROLE_TEXT, "Not saved");
    lv_obj_t *button = emp_test_find(emp_test_screen(), EMP_ROLE_BUTTON, "Save");
```

- The name of a label is its text. Thus `emp_accessibility_name(label)` reads the text that the user sees. If the app sets `accessible_name`, the name is that value.
- `emp_test_find` needs the full name. If no widget or more than one matches, it returns `NULL`, and the log lists the candidates.
- A plain LVGL widget has no role. Give it one with `emp_accessibility_set`.

The option `EMP_BUILD_TESTKIT` builds the library `empennage::testkit`. It does not build the tests of Empennage, thus `ctest` lists only the tests of the app. Set it before you add Empennage:

<!-- code: part of examples/app_with_test/CMakeLists.txt -->
```cmake
set(EMP_BUILD_TESTKIT ON) # The library empennage::testkit, without the tests of Empennage
add_subdirectory("${EMPENNAGE_DIR}" empennage)
```

Then add the test:

<!-- code: part of examples/app_with_test/CMakeLists.txt -->
```cmake
add_executable(test_ui test_ui.c ui.c)
target_link_libraries(test_ui PRIVATE empennage::testkit)
set_target_properties(app_with_test test_ui PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)

enable_testing()
add_test(NAME ui COMMAND test_ui)
set_tests_properties(ui PROPERTIES ENVIRONMENT
  "EMP_TEST_GOLDEN_DIR=${CMAKE_CURRENT_SOURCE_DIR}/golden;EMP_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-images")
```

The folder is a project of its own. These commands build it and run its test:

```sh
cmake -S examples/app_with_test -B build/app_with_test
cmake --build build/app_with_test --config Debug
ctest --test-dir build/app_with_test -C Debug --output-on-failure
```

The first run of a new test fails, because its golden image is missing. This command makes the image. Look at it before you commit it:

```sh
cmake -E env EMP_TEST_UPDATE_IMAGES=1 ctest --test-dir build/app_with_test -C Debug
```

The testkit reads these environment variables:

| Variable | Meaning | Default |
| --- | --- | --- |
| `EMP_TEST_GOLDEN_DIR` | The folder that contains `<renderer>/<name>.png` | `golden` in the working folder |
| `EMP_TEST_OUTPUT_DIR` | The folder for the images of a failed check | `test-images` in the working folder |
| `EMP_TEST_UPDATE_IMAGES` | `1` writes the golden images that are missing or different | `0` |
| `EMP_TEST_RENDERER` | `software` or `vulkan`. See [Renderers](#renderers). | `software` |

## Write a test

`src/testkit/tests/test_button_click.c` is a full example. It starts the app with `emp_test_start`, makes a button of LVGL, and then clicks it:

<!-- code: part of src/testkit/tests/test_button_click.c -->
```c
    emp_check(emp_test_run(100) == EMP_OK, "the app runs");
    emp_check(lv_obj_get_x(button) == 100 && lv_obj_get_y(button) == 100, "the button is in the center");

    emp_check(emp_test_click(button) == EMP_OK, "the test clicks the button");
    emp_check(app.clicks == 1U, "the callback of the button runs one time");

    emp_check(emp_test_run(100) == EMP_OK, "the app runs after the click");
    emp_check_image("button_clicked");

    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
```

- **Time** moves only in `emp_test_run`. Each frame is 10 ms or less, and each frame draws the changes.
- **Input** functions run the callbacks before they return. Positions are logical pixels, but the `lv_obj_get` functions return display pixels.
- **Geometry:** LVGL calculates the layout when it draws a frame. Call `emp_test_run(0)` before you read the size or the position of a new widget.
- **Allocations:** compare two values of `emp_test_allocation_count`. The software renderer of LVGL allocates memory for each widget that it draws. Thus the value also grows in a frame that only draws a change. An idle frame allocates nothing. For a frame that draws, use `emp_test_own_allocation_count`. It counts only the allocations of Empennage code, and a steady frame has none.
- **Keyboard:** a widget receives keys only if it is in the focus group of its window and has the focus. In a new window, no widget has the focus: press Tab, click the widget, or call `lv_group_focus_obj`. A component adds itself to the group. For a plain LVGL widget, use `emp_focus_join`. To hold a key, use `emp_test_hold_text`.

`docs/build.md` describes the test list.

## Renderers

A test does not name its renderer. The environment variable `EMP_TEST_RENDERER` selects it: `software` (the default) or `vulkan`. To run all tests with a different renderer:

```sh
cmake -E env EMP_TEST_RENDERER=vulkan ctest --preset linux-gcc-debug
```

`docs/renderers.md` lists the visible differences of the two renderers. One entry in the test list runs a test on both renderers:

```cmake
emp_add_test(draw_box MODULE draw SOURCES test_box.c VULKAN)
```

- CTest then has two tests: `draw_box` uses the software renderer, and `draw_box_vulkan` uses Vulkan. The second one also has the label `vulkan`. Each one has its own golden images.
- `VULKAN_ONLY` in place of `VULKAN` is for a test of the Vulkan code itself. CTest then has only `<name>_vulkan`.
- The Vulkan tests need the option `EMP_TEST_VULKAN`, which is off by default. The programs always compile.

```sh
cmake --preset linux-gcc-debug -D EMP_TEST_VULKAN=ON
cmake --build --preset linux-gcc-debug
ctest --preset linux-gcc-debug -L vulkan
```

The Vulkan tests need a driver with Vulkan 1.3 and the Vulkan validation layers. If one of them is missing, the tests fail. They are not skipped. The testkit and the tests for Vulkan windows also accept a driver that draws with the CPU, with `emp_vulkan_accept_cpu` of `vulkan_surface.h`. An app cannot do this. On Ubuntu, install `mesa-vulkan-drivers` and `vulkan-validationlayers`. On Windows, install the driver of the GPU and the Vulkan SDK.

With the address sanitizer, the leak check also sees the drivers. The `vulkan` job in `.github/workflows/ci.yml` has two environment variables that prevent false alarms.

The validation layers are on in each test, and each of their messages is a failed check. `gpu_validation_vulkan` proves this with an intentional error. In a debug build, a draw task that the Vulkan renderer cannot draw is also a failed check, and `draw_unsupported_vulkan` proves this. A release build does not report such a task. This command shows the GPU, its driver and its features:

```sh
ctest --preset linux-gcc-debug -R gpu_device_report -V
```

A test that is only for one renderer can also set `config.renderer` in `emp_test_desc_t`.

### Tests of errors and a driver reset

| Test | What it proves |
| --- | --- |
| `start_fallback` | `EMP_RENDERER_AUTO` and `EMP_RENDERER_VULKAN` without a Vulkan library, with an old one, without a suitable GPU, with a driver that draws with the CPU and after a failed start. With `EMP_RENDERER_AUTO` the log contains one warning and no error. |
| `draw_reset` | `emp_test_reset_gpu` changes no pixel and no value of an app with two windows. Many resets do not increase the memory that Empennage uses. The test does not see the memory of the driver. |
| `draw_memory_growth` | The memory of LVGL and Empennage does not grow in 1500 frames of a steady UI, a UI that scrolls, and a UI that changes its states, with both renderers. |
| `draw_full_memory` | The memory for the objects of a frame is full. The frame is then drawn again. |
| `draw_changing_canvas` | A canvas that changes in each frame makes no new Vulkan buffer. |
| `draw_failures` | A Vulkan function returns an error in a frame. The number of tries has a limit, and `emp_run` then returns the error. |
| `draw_failed_restarts` | After a reset, each Vulkan function returns an error, one after the other. The next try repairs the renderer. |

A real reset of the driver needs a person. On Windows, open an app with Vulkan and press Win+Ctrl+Shift+B. The monitor becomes black for a short time, and the app then shows its UI again. All other programs that use the GPU also see this reset.

## Tests with a real window

Most tests use the windowless app. Only these tests of the platform module and the devtools module open a window of the system. They are short, and only `platform_x11_window` takes the keyboard focus. CTest runs them one after the other, because windows on one monitor disturb each other. Other tests can run beside them.

A test preset runs 4 tests at the same time. A test that measures time or CPU time also has the word `ALONE` in its `emp_add_test` entry. CTest then runs no other test beside it. To run all tests one after the other, add `-j 1` to the command.

| Test | What it proves |
| --- | --- |
| `platform_real_window` | A window opens, shows the widgets, changes its size and closes. The app starts and stops two times. |
| `platform_real_input` | SDL3 events for the mouse, the wheel, fingers, the keyboard and text reach the widgets. The test puts the events into the queue of SDL3. |
| `platform_real_focus` | The focus of two windows starts and moves with the keys of SDL3. A key changes only the focus of its own window. |
| `platform_window_options` | A window without a border, above the others, or at a position. A position on no monitor has no effect. |
| `platform_real_windows` | `EMP_WINDOWS_MAX` windows show their own UI, get only their own events and close in different orders. |
| `platform_real_clipboard` | The app exchanges text with a different program. Invalid text and an image do not damage the app. |
| `platform_event_loop` | An animation draws more than 40 frames in one second. An idle app uses 25 ms of CPU time or less in one second and draws no frame. A timer or a different thread ends the wait. |
| `platform_messages_window` | A message of a different thread wakes an idle app. An endless chain of messages does not stop the frames, `emp_quit` or `emp_stop`. A message runs when SDL3 reports a new size during a drag, and its handler can wait for a thread that sends a message. |
| `platform_stop_window` | A callback of a widget, a message handler and `on_close` call `emp_stop` while `emp_run` runs. |
| `platform_drag` | Windows only. The test starts the event loop that Windows runs while the user drags an edge, with the message of the system menu. A message runs during the drag. Its handler ends the drag with `emp_quit`, `emp_window_close` or `emp_stop`. |
| `devtools_theme_watch_idle` | An idle app with a theme watch obeys the limits of `platform_event_loop`. |
| `mcp_idle` | An idle app with an MCP server obeys the same limits. |
| `platform_pixel_order` | The app reads the pixel order from the font settings of the user, and an app can select a different one. Only the test process sees the settings of the test. |
| `platform_wayland_image` | Wayland only. The process loads no OpenGL library. A steady frame allocates nothing, and each window has one block of shared memory. The test stops the compositor for a short time: the app continues, and the last image appears later. A window closes while LVGL draws it. |
| `platform_x11_window` | Linux only. A second X11 program moves the mouse, presses keys, changes the size and the scale, and closes the window. It reads the image from the X server. |
| `platform_vulkan_window_vulkan` | The window shows the Vulkan image, only the changed areas are copied, and an idle or minimized window submits no frame. The size changes in each present mode. |
| `platform_vulkan_window_errors_vulkan` | The app continues if the swapchain is out of date or suboptimal, if a window is hidden, and if a submission fails. A GPU without a necessary function gives a clear error. |
| `platform_vulkan_windows_vulkan` | Two windows show their own Vulkan images. A window closes, and the app stops, while the size changes. |
| `platform_vulkan_slow_window_vulkan` | A window keeps its frame rate beside a slow, hidden or minimized window. Beside a window that changes its size, it continues. The test writes the frame rates to its output. |
| `platform_vulkan_window_order_vulkan` | Up to `EMP_WINDOWS_MAX` windows open, close and change their size and scale in a random order with a fixed seed, also in callbacks. All of them use one GPU device and one glyph texture. |
| `platform_vulkan_components_vulkan` | A window shows a button, a checkbox and a slider. The image is equal to the golden image of the software renderer, except for the differences in `docs/renderers.md`. |
| `platform_vulkan_pixel_order_vulkan` | The pixel order of the monitor changes, and each image of the window then has the text for the new order. |
| `platform_vulkan_fallback_vulkan` | Vulkan cannot show images in the first window. With `EMP_RENDERER_AUTO`, the software renderer draws the window, and Vulkan stops. |
| `platform_vulkan_reset_vulkan` | Each Vulkan function for windows returns a lost device, a lost surface or a different error one time. Two windows show their UI again. A lost surface changes only its own window. |
| `platform_vulkan_reset_windows_vulkan` | The driver resets while the windows are idle, minimized, hidden or new, while an image is late, during a drag, and before the app stops. An idle app uses almost no CPU time. |

What each system proves:

| System | Proves | Does not prove |
| --- | --- | --- |
| Linux CI jobs | All tests with the X11 driver of SDL3. `xvfb-run` supplies an X server without a monitor. The `vulkan` job runs the tests for Vulkan windows with the software driver of Mesa and the validation layers. | A window manager, monitors with different scales |
| The CI job "Windows on Wayland" | The tests with a window and the first page of the gallery work with the Wayland driver of SDL3 and the software renderer. The compositor is labwc without a monitor. The tests run at a display scale of 1, 1.5 and 2. | The Vulkan renderer, other compositors, the clipboard, input from the compositor, a change of the scale while a window is open |
| Windows CI jobs | All tests except `platform_x11_window` and the tests for Vulkan windows, with the Windows driver of SDL3 | Input from a real mouse, touch screen and keyboard, a drag of the edge with the mouse, a change of the scale or the monitor |
| The job for an app with its own SDL3 | Start and stop without a window | A window |

- **Vulkan windows:** the tests with `vulkan` in their names need `EMP_TEST_VULKAN`. They load `vulkan_spy`, a Vulkan library for tests that gives all calls to the library of the system. It counts the submissions, the images and the copied pixels. It can also return errors that a computer in CI does not have, and act as a slow or hidden window, as an old Vulkan library or as a computer without a GPU. `vulkan_faults.c` returns an error from each other function. The tests `start_fallback`, `draw_failures` and `draw_failed_restarts` use the library without a window. `emp_use_vulkan_spy` in the test list gives it to a test. The tests read the image of the window from the X server or from Windows, not from Vulkan.
- **Other programs:** programs that record or draw over other windows, for example OBS Studio, add their own Vulkan code to each app. The validation layers also report the errors of this code. For this reason, the tests for Vulkan windows set `VK_LOADER_LAYERS_DISABLE=~implicit~`.
- Without an X11 or Wayland display, these tests are skipped. In CI they fail instead. To run them without a monitor, use `xvfb-run --auto-servernum ctest --preset <preset>`.
- `platform_x11_window` needs an X server that moves the mouse for a different program. A Wayland desktop does not do this, and the test is then skipped.
- `platform_real_clipboard` does not touch the clipboard of the user. On Windows it makes a new window station, which has its own clipboard. On X11 this is not possible, thus the test runs only in CI or with the environment variable `EMP_TEST_CLIPBOARD=1`. Set it only for an X server without a user, for example `xvfb-run`.
- `platform_wayland_image` needs the process number of the compositor, thus it runs only with `.github/run-wayland.sh`. Without it, the test is skipped.
- On Wayland, `SDL_GetWindowSurface` does not have the image of the software renderer. A test reads the image with `window_image.h`.
- To test Wayland as CI does, install `labwc` and `wlr-randr`, then run this command. The number is the display scale. `ci.yml` has the list of the tests.

  ```sh
  bash .github/run-wayland.sh 1.5 ctest --preset linux-gcc-asan -R 'platform_real_window|platform_event_loop'
  ```

- These tests with a window are not in the Wayland job:

  | Test | Reason |
  | --- | --- |
  | `platform_x11_window` | A second X11 program moves the mouse and presses keys. A Wayland compositor does not permit this. |
  | `platform_real_clipboard` | The other program is an X11 program. |
  | `platform_vulkan_...` | They read the image of the window from the X server. |
  | `platform_drag` | It is only for Windows. |

- A new test with a window that does not need X11 must be in the `TESTS` value of the Wayland job in `ci.yml`.
- The address sanitizer finds memory that libX11 does not release. `src/platform/tests/system_leaks.supp` lists the SDL3 functions that call them, and the tests ignore only these leaks.
- A test that opens a window has the word `WINDOW` in its `emp_add_test` entry. All other tests get the dummy video driver of SDL3, thus they can call `emp_start` without a monitor. The dummy driver looks for events each millisecond, thus an idle test cannot use it.

### Test with two monitors

No test can change the monitor of a window. Do these steps on Windows with two monitors that have different scales, for example 100 % and 150 %. Each app with a window and some text is sufficient.

1. Move a window slowly to the other monitor and back. The text has the same size as the text of other apps on each monitor, and the layout does not change. The window does not jump between the two sizes, also if you stop between the monitors.
2. Do the same with a window that has a fixed size.
3. Maximize a window, move it with Win+Shift+Right, and restore it. It has its old size in logical pixels.
4. Put a window at the left edge with Win+Left, then use Win+Shift+Right. It fills one half of the other monitor.
5. Change the scale of a monitor in the Windows settings while a window is open.
6. If the monitors have different frequencies, move an animation to the faster monitor. It becomes smoother.
7. Use the Vulkan renderer, and look at the text with the magnifier of Windows. Its edges have colors. Turn a monitor to portrait format in the Windows settings. The text in a window on this monitor becomes grayscale, and the text on the other monitor keeps its colors.
8. Turn off ClearType in the Windows settings, then click the window. Its text becomes grayscale.

## Tests with more than one thread

The CI job `linux-clang-tsan` runs these tests with the thread sanitizer. To run them on your computer:

```sh
cmake --preset linux-clang-tsan
cmake --build --preset linux-clang-tsan
ctest --preset linux-clang-tsan -R 'platform_messages|platform_stop|platform_wrong_thread|platform_event_loop|platform_local_socket|core_ui_thread|theme_file_threads|devtools_theme_watch$|mcp_server|mcp_idle'
```

| Test | What it proves |
| --- | --- |
| `platform_messages` | Several threads send messages at the same time. Each accepted message runs one time, in the order of its thread. Threads that send during `emp_start` and `emp_stop` lose no accepted message. |
| `core_ui_thread` | Each thread sees that it is not the UI thread. |
| `platform_event_loop` | A message of a different thread wakes the event loop. See the table above. |
| `devtools_theme_watch` | The watch of a theme file refuses a different thread. |
| `platform_local_socket` | Two threads exchange lines of up to 3 MB. A cancel ends the wait of a different thread and each later wait. |
| `mcp_server` | A client calls tools while the UI thread runs or is blocked, and while `emp_mcp_stop` or `emp_stop` runs. |
| `platform_messages_window` | The wake of the event loop. See the table above. |
| `platform_stop_in_callback`, `platform_stop_window` | A callback calls `emp_stop`. The first test also sends a message from a different thread before the stop starts. |
| `platform_wrong_thread` | A public function refuses a call from a different thread. In a debug build it is an assertion. Add a line to its table for each new public function that calls `emp_check_ui_call`. |
| `theme_file_threads` | Two threads read theme files at the same time, before `emp_start`. |

- A new test with threads must be in the `tests` value of this job in `ci.yml`.
- `gpu_validation` also starts a thread, but it needs Vulkan. The driver of Mesa has threads that the sanitizer does not know, thus this test is not in the list.
- The sanitizer reports no false errors of SDL3, mimalloc or the system libraries, thus there is no list of ignored errors. If you must add one, give the reason for each line.
- **Threads in a test:** use `src/platform/tests/test_thread.h` for a thread that runs during `emp_stop`. `emp_stop` also stops SDL3, and `SDL_WaitThread` then returns before the thread ends. Such a thread must not call SDL3.

## Fuzz tests

A fuzz test gives random input to a function that reads data from outside of the app. libFuzzer changes correct inputs and keeps each input that reaches new code. The address and undefined behavior sanitizers find wrong memory accesses. The fuzz tests need Clang on Linux:

```sh
cmake --preset linux-clang-fuzz -D EMP_FUZZ_SECONDS=60
cmake --build --preset linux-clang-fuzz
ctest --preset linux-clang-fuzz
```

The test preset runs all fuzz tests at the same time, thus `EMP_FUZZ_SECONDS` is also the time of the full run. If you add a fifth fuzz test, increase `jobs` of the test preset only if the computer has more than 4 processors.

| Test | Input |
| --- | --- |
| `fuzz_theme_file` | The text of a theme file. After an error, the theme must be the old one, and the error must have a place. |
| `fuzz_json` | JSON text. The writer writes each correct string again, and the reader must return the same string. |
| `fuzz_utf8` | Text from the user, the clipboard or the app |
| `fuzz_font` | A font file. The test corrects the checksums, because `emp_font_add` rejects a font with a wrong one. It then makes the images of some glyphs. |

- **Repeat a failure:** libFuzzer writes the input to `build/linux-clang-fuzz/tests/fuzz/failures`. Run the program with this file, for example `fuzz_font failures/font-crash-<number>`. CI uploads the folder after a failure.
- **After the correction,** add the input to a usual test of the module, for example `theme_file_damaged`.
- To search for hours, run a program directly with `-max_total_time=0` and the folder `corpus/<name>`.
- A new reader needs a new fuzz test in `tests/fuzz`.

## Golden images

`emp_check_image("button_clicked")` compares the last frame with a golden image. The check fails if the golden image does not exist.

| Path | Content |
| --- | --- |
| `src/<module>/tests/golden/<renderer>/<name>.png` | The golden image. Each module and renderer has its own folder. |
| `build/<configure preset>/test-images/<module>/<renderer>/<name>.actual.png` | The frame of a failed check |
| `<name>.expected.png` in the same folder | A copy of the golden image |
| `<name>.difference.png` in the same folder | The frame in dark gray. Each pixel that is too different is red. |

- Each golden image belongs to one test. The name contains only `a-z`, `0-9` and `_`.
- Keep the window small. A typical image has 320 x 240 pixels.
- **Tolerance:** each color channel of each pixel can have a difference of 2 from 255. No pixel can have more. This value accepts different rounding, but not a visible change: `testkit_image_change` proves that one light gray pixel on white fails. Do not increase the tolerance to make a test pass.
- CI compares the same golden images on MSVC, GCC, Clang and the sanitizer builds.

### Update golden images

Run the tests of the module with `EMP_TEST_UPDATE_IMAGES=1`. The command is the same on Windows and Linux:

```sh
cmake -E env EMP_TEST_UPDATE_IMAGES=1 ctest --preset <preset> -L <module>
```

- The testkit writes only the images that are missing or different. It prints `UPDATED` and the path for each one if you add `-V` to the command.
- To update one image, use `-R <test>` in place of `-L <module>`.
- The images of the Vulkan renderer come from Mesa's software Vulkan driver, because CI uses it. Update them on a computer that uses this driver, with `EMP_TEST_VULKAN` and `-L vulkan`. A GPU can give small differences.
- Then run the tests again without the variable.

### Review a changed image

1. Before the update, run the test and open the difference image. Each red pixel must have a reason in your change.
2. After the update, run `git status`. Only images of your module can be in the list.
3. Look at each new image. Do not commit an image that you did not look at.
4. Name the reason for each changed image in the commit message.
5. The reviewer compares the old and the new image. GitHub shows both in the diff.

### A failure in CI

A job with a failed test uploads its images as the artifact `test-images-<preset>`. Download it from the page of the run, or use this command:

```sh
gh run download <run> -n test-images-<preset>
```

## Code in the docs

A build with tests compiles each block of C code in the README and in `docs/*.md`, with the same warnings as the code of Empennage. `tests/docs` has the script. A comment directly before a block tells how:

| Comment | Meaning |
| --- | --- |
| None | The block is a part of a source file. All blocks of one page are in the same file. |
| `<!-- code: in a function -->` | The block is a part of a function. `parent` is a widget. |
| `<!-- code: with` and more lines before `-->` | The lines are C code that the block needs, but the reader does not see. |
| `<!-- code: part of <file> -->` | The block is equal to a part of this file. This is also possible for other languages. |

The test `docs_facts` compares the tables with the headers: the fields of a style, the error codes, the versions of the dependencies and the links.
