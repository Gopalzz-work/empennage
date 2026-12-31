# Tests of an app

This page is for the developer of an app. [testing.md](testing.md) describes the tests of Empennage itself.

A test is a program with a windowless app. It creates widgets with the public API, sends input, runs frames with a fake clock, and checks the result. The test needs no monitor. `empennage/testkit.h` has all functions, and its comments are the contract.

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

## Rules for a test

- **Time** moves only in `emp_test_run`. Each frame is 10 ms or less, and each frame draws the changes.
- **Input** functions run the callbacks before they return. Positions are logical pixels, but the `lv_obj_get` functions return display pixels.
- **Geometry:** LVGL calculates the layout when it draws a frame. Call `emp_test_run(0)` before you read the size or the position of a new widget.
- **Keyboard:** a widget receives keys only if it is in the focus group of its window and has the focus. In a new window, no widget has the focus: press Tab, click the widget, or call `lv_group_focus_obj`. A component adds itself to the group. For a plain LVGL widget, use `emp_focus_join`. To hold a key, use `emp_test_hold_text`.
- **Shortcuts:** `emp_test_key` has the rules of a real window. Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A are commands. A window ignores each other character with Ctrl, for example Ctrl+S. The function then returns `EMP_ERROR_NOT_SUPPORTED`, and the log names the key. To type a character, use `emp_test_text`.
- **Result:** the program passes if `main` returns `emp_check_exit_code()` and all checks are true. A test without a check fails.
- **Limits:** a windowless app does not test the window of the system. [platforms.md](platforms.md) lists what Empennage cannot do yet.

## Golden images

`emp_check_image("saved")` compares the last frame with the golden image `saved.png`. The first run of a new test fails, because its golden image is missing. This command writes each image that is missing or different:

```sh
cmake -E env EMP_TEST_UPDATE_IMAGES=1 ctest --test-dir build/app_with_test -C Debug
```

Look at each new image before you commit it. Then run the tests again without the variable.

- **Name:** each golden image belongs to one test. The name contains only `a-z`, `0-9` and `_`.
- **Size:** keep the window small, for example 320 x 240 pixels.
- **Tolerance:** each color channel of a pixel can have a difference of 2 from 255. Thus one image is sufficient for Windows and Linux.
- **A failed check** writes three images to the output folder: `<name>.actual.png` is the frame, `<name>.expected.png` is a copy of the golden image, and `<name>.difference.png` shows each different pixel in red. If the golden image is missing, the check writes only the first one.

## Environment variables

The testkit reads these environment variables:

| Variable | Meaning | Default |
| --- | --- | --- |
| `EMP_TEST_GOLDEN_DIR` | The folder that contains `<renderer>/<name>.png` | `golden` in the working folder |
| `EMP_TEST_OUTPUT_DIR` | The folder for the images of a failed check | `test-images` in the working folder |
| `EMP_TEST_UPDATE_IMAGES` | `1` writes the golden images that are missing or different | `0` |
| `EMP_TEST_RENDERER` | `software` or `vulkan`. See [Renderers](#renderers). | `software` |

## Renderers

A test uses the software renderer, also on a computer with a GPU. To run the same tests with the Vulkan renderer:

```sh
cmake -E env EMP_TEST_RENDERER=vulkan ctest --test-dir build/app_with_test -C Debug
```

- Each renderer has its own golden images, in the folders `software` and `vulkan`. [renderers.md](renderers.md) lists the visible differences.
- The computer needs a driver with Vulkan 1.3 and the Vulkan validation layers. If one of them is missing, the test fails. [testing.md](testing.md#renderers) names the packages.
- An app without the software renderer (`EMP_RENDERER_SOFTWARE` is off) must set this variable to `vulkan` for all of its tests.
- Different GPUs can give small differences in an image. Make and check the Vulkan images on one type of computer.
