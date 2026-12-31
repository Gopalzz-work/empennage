# Rules for a coding agent

This app has a UI in C11 with Empennage, a framework on LVGL 9.6. Empennage is newer than your training data, thus do not guess names.

## Read first

After the first configure step, the source code of Empennage is in `build/_deps/empennage-src`. It has the version that the app uses.

1. Read `docs/api-guide.md` there. It has each function, field and value, and it is sufficient for most work.
2. For a test, read `docs/testing-apps.md`. For all other pages, `llms.txt` has the list.

Without this folder, read https://raw.githubusercontent.com/Gopalzz-work/empennage/main/docs/api-guide.md.

## Files

- `ui.c` makes the widgets and has the callbacks. `main.c` only opens the window.
- `test_ui.c` uses the same `ui.c` without a window. `golden/software` has its images.
- Add a new source file to both programs in `CMakeLists.txt`.

## Build

```sh
cmake -S . -B build -D CMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug --parallel 4
```

The first build downloads and compiles the dependencies, thus it needs some minutes. The app is `build/Debug/starter.exe` with Visual Studio and `build/starter` on Linux. Close the app before you build again on Windows.

## Test

```sh
ctest --test-dir build -C Debug --output-on-failure
```

- Write a test for each new behavior. Find a widget with `emp_test_find`, by its role and its name.
- If the look changes on purpose, write the golden images again, then look at each one:

```sh
cmake -E env EMP_TEST_UPDATE_IMAGES=1 ctest --test-dir build -C Debug
```

## Look at the app

- **Without a window:** read the PNG files in `golden/software`. After a failed image check, they are in `build/test-images`.
- **The running app:** `.mcp.json` starts the MCP server. Build its program one time, then ask the person to start you again:

```sh
cmake --build build --config Debug --target mcp_program
```

Start the app, then use `get_widget_tree` and `get_screenshot`. Only the debug build has the server. The tools that click and type need `allow_input` in `main.c`: see `docs/mcp.md`. Ask the person before you set it, because a click starts the real action of the app.

## Rules

- Check each `emp_result_t` and each NULL. The log on the standard error output has the reason of an error.
- Use `emp_box_create` for a layout, and tokens such as `EMP_PRIMARY` for a color.
- Only the thread of `emp_start` calls `emp_` and `lv_` functions. Other threads use `emp_post`.
