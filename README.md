# Empennage

Empennage is a UI framework for desktop apps in C11. It adds these parts to [LVGL](https://lvgl.io):

- **Styles** with the names and the scales of Tailwind CSS, as C structs. The compiler finds a wrong field name.
- **Themes** that an app can change while it runs, with a light and a dark theme.
- **Components:** button, label, checkbox, switch, slider, select, tabs, text input, dialog and table, and a box for the layout.
- **A Vulkan renderer**, and the software renderer of LVGL for a computer without a usable GPU.

An app can use the functions of LVGL and Empennage together.

![A page of the gallery app with an open dialog](examples/gallery/tests/golden/software/dialog_open_light.png)

## Start here

Copy the folder [examples/starter](examples/starter) out of this repo. It is a small app with a form, a test and a golden image, and CMake downloads Empennage. The first lines of its `CMakeLists.txt` have the commands. For a coding agent, it has `AGENTS.md` with the rules and `.mcp.json` for the running app.

## A window with a styled button

<!-- code: part of examples/fetch_content/main.c -->
```c
/* A window with one styled button. */

#include <empennage/empennage.h>

#include <stdio.h>
#include <stdlib.h>

static const emp_style_t page = {.flow = EMP_COLUMN, .items = EMP_CENTER, .justify = EMP_CENTER};

static const emp_style_t save_style = {
    .radius = EMP_RADIUS_FULL, .shadow = EMP_SHADOW_MD, .bg = EMP_EMERALD_700, .text_color = EMP_WHITE,
    .hover = {.bg = EMP_EMERALD_800},
    .pressed = {.bg = EMP_EMERALD_900},
};

static void save(lv_obj_t *button, void *user_data)
{
    (void)user_data;
    (void)emp_button_set_text(button, "Saved"); /* The log has the reason of an error. */
}

static emp_result_t run_app(void)
{
    emp_window_t *window = NULL;
    emp_result_t result = emp_window_open(&(emp_window_desc_t){.title = "Hello", .width = 320, .height = 200}, &window);
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_t *screen = emp_window_screen(window);
    result = emp_style_apply(screen, &page);
    if (result != EMP_OK) {
        return result;
    }
    const emp_button_desc_t save_button = {.text = "Save", .on_click = save, .style = &save_style};
    return emp_button_create(screen, &save_button) != NULL ? emp_run() : emp_last_error();
}

int main(void)
{
    /* The reason for the software renderer: this window uses 8 MB of memory, and with Vulkan, the default, 100 MB. */
    emp_result_t result = emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE});
    if (result == EMP_OK) {
        result = run_app();
        (void)emp_stop(); /* It can fail only before emp_start or on a different thread. */
    }
    if (result != EMP_OK) {
        (void)fprintf(stderr, "The app stopped: %s\n", emp_result_text(result));
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
```

The example selects the software renderer, because it is a small app. The default is Vulkan. [A table](docs/renderers.md#which-renderer-for-which-app) helps you to choose.

## Add Empennage to an app

You need CMake 3.28 or later, a C compiler and a C++ compiler. Your app can use C only. You do not need the Vulkan SDK or a shader compiler. On Ubuntu, [install-linux-packages.sh](.github/install-linux-packages.sh) installs the packages for X11 and Wayland. On a new system, `install-linux-packages.sh cmake g++ make` also installs the build tools.

**With FetchContent.** CMake downloads Empennage and its dependencies. No release exists yet, thus the example uses the branch `main`. Use the full hash of a commit in `GIT_TAG` to get the same code in each build.

<!-- code: part of examples/fetch_content/CMakeLists.txt -->
```cmake
include(FetchContent)
FetchContent_Declare(empennage
  GIT_REPOSITORY https://github.com/Gopalzz-work/empennage.git
  GIT_TAG main # No release exists yet. The full hash of a commit gives the same code in each build.
)
FetchContent_MakeAvailable(empennage)

add_executable(hello main.c)
set_target_properties(hello PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_link_libraries(hello PRIVATE empennage::empennage)
```

**With a copy of the source code**, for example a git submodule: use `add_subdirectory`. CMake downloads the dependencies.

[examples/fetch_content](examples/fetch_content) and [examples/subdirectory](examples/subdirectory) are the smallest full projects for the two ways. [examples/app_with_test](examples/app_with_test) is an app with a test, and [docs/testing-apps.md](docs/testing-apps.md) describes it. [docs/build.md](docs/build.md) describes the build options, a build without a download, and an app with its own LVGL or SDL3.

## Platforms

| System | Compiler | Status |
| --- | --- | --- |
| Windows, x64 | MSVC 19.44 (Visual Studio 2022) | CI runs the tests with the software renderer. The Vulkan renderer was tested on one computer with an AMD GPU, but not in CI. |
| Ubuntu 24.04 with X11, x64 | GCC 13.3, Clang 18.1 | CI runs the tests with the software renderer. |
| Ubuntu 26.04 with X11, x64 | GCC 15.2 | CI runs the Vulkan tests with the software Vulkan driver of Mesa. |
| Ubuntu 24.04 with X11, ARM64 | GCC 13.3 | CI runs the tests with the software renderer. Nobody tested a real device, for example a Raspberry Pi. |
| Ubuntu 24.04 with Wayland, x64 | GCC 13.3 | CI runs the tests with a window and the gallery in the compositor labwc, with the software renderer. The Vulkan renderer is not tested there. |
| Windows with MinGW-w64 | GCC, Clang | Not tested in CI |
| macOS and others | | Not supported |

The Vulkan renderer needs a GPU with Vulkan 1.3. A Raspberry Pi 4 or 5 has it with Mesa 24.3 or later. A Vulkan driver that draws with the CPU is not sufficient. Without a GPU, an app uses the software renderer, if it does not ask for Vulkan only. [docs/renderers.md](docs/renderers.md) describes the selection and the differences. [docs/platforms.md](docs/platforms.md) lists what is not tested, and the known limits.

## Dependencies

CMake downloads these versions, and CI tests only these:

| Dependency | Release tag |
| --- | --- |
| LVGL | `v9.6.1` |
| SDL3 | `release-3.4.22` |
| FreeType | `VER-2-15-0` |
| mimalloc | `v3.7.3` |
| Vulkan headers | `v1.4.372` |

## Documentation

| Subject | Page |
| --- | --- |
| All functions, fields and values on one page | [docs/api-guide.md](docs/api-guide.md) |
| For a developer who knows LVGL | [docs/from-lvgl.md](docs/from-lvgl.md) |
| Styles, states, layout and transitions | [docs/styles.md](docs/styles.md) |
| Each Tailwind utility and its style field | [docs/tailwind.md](docs/tailwind.md) |
| Themes, and themes from a file | [docs/themes.md](docs/themes.md), [docs/theme-files.md](docs/theme-files.md) |
| Components | [docs/using-components.md](docs/using-components.md) |
| Plain LVGL widgets and the display scale | [docs/display-scale.md](docs/display-scale.md) |
| Threads | [docs/threads.md](docs/threads.md) |
| Errors and the log | [docs/errors.md](docs/errors.md) |
| Fonts | [docs/fonts.md](docs/fonts.md) |
| Inspector | [docs/inspector.md](docs/inspector.md) |
| MCP server for coding agents | [docs/mcp.md](docs/mcp.md) |
| Tests of an app | [docs/testing-apps.md](docs/testing-apps.md) |
| Versions and the public API | [docs/versioning.md](docs/versioning.md) |
| Plan for the next versions | [docs/roadmap.md](docs/roadmap.md) |

A coding agent starts with [llms.txt](llms.txt).

To change Empennage itself, start with [docs/build.md](docs/build.md) and [docs/modules.md](docs/modules.md). [GLOSSARY.md](GLOSSARY.md) defines the terms.

The app in [examples/gallery](examples/gallery) shows each component in each state. These commands build and start it on Linux:

```sh
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release --target example_gallery
build/linux-gcc-release/examples/gallery/example_gallery
```

## License

Empennage has the [MIT license](LICENSE). It contains the fonts Inter, Montserrat and Font Awesome 5, which have the SIL Open Font License 1.1. Your app must give this license to its users: see [docs/fonts.md](docs/fonts.md#the-license-of-inter). [THIRD_PARTY.md](THIRD_PARTY.md) lists the licenses of all dependencies.

To report a vulnerability, read [SECURITY.md](SECURITY.md). To change Empennage, read [CONTRIBUTING.md](CONTRIBUTING.md).
