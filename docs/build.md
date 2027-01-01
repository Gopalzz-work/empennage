# Build

Empennage needs CMake 3.28 or later, a C11 compiler and a C++ compiler. The C++ compiler is necessary because the LVGL build files enable C++. Empennage has no C++ code, and an app can use C only.

On Ubuntu, `.github/install-linux-packages.sh` installs the packages that SDL3 needs. Its arguments are more packages. On a new system, add the build tools: `bash .github/install-linux-packages.sh cmake g++ make`.

## Build and test this repo

```sh
cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug
ctest --preset linux-gcc-debug
```

The result is in `build/<configure preset>`.

| Configure preset | Use |
| --- | --- |
| `windows-msvc` | Visual Studio 2022 or later. Its build and test presets are `windows-msvc-debug` and `windows-msvc-release`. A developer command prompt is not necessary. |
| `windows-gcc-debug`, `windows-clang-debug` | MinGW-w64 compilers and Ninja in `PATH` |
| `linux-gcc-debug`, `linux-clang-debug`, `linux-gcc-release` | Ninja |
| `linux-gcc-asan`, `linux-clang-asan` | Address and undefined behavior sanitizers |
| `linux-clang-tsan` | Thread sanitizer |
| `linux-clang-fuzz` | Fuzz tests. See `docs/testing.md`. |

- To run the tests of one module, use `ctest --preset <preset> -L <module>`.
- To use a different build folder, use `cmake --preset <preset> -B <folder>`, then `cmake --build <folder>` and `ctest --test-dir <folder>`.
- Do not put the source folder or the build folder below `AppData` on Windows if you use a Visual Studio preset. MSBuild does not track files there. It then does not build again after a change in a header or a library.
- With MSVC, the target `empennage::empennage` turns off the incremental link (`/INCREMENTAL:NO`) of each program that uses it, thus also of an app. With an incremental link, `link.exe` keeps old data of the library and sometimes stops with `LNK1235` or `LNK1236`. "Edit and Continue" of Visual Studio needs the incremental link, thus it does not work.
- The first configure step examines the system for SDL3. With MinGW it can take more than 5 minutes. Keep the build folder.

## Check the code rules

Run this command before you push. It checks all rules that a tool can detect, on Windows and Linux:

```sh
cmake -P tools/code-rules/check.cmake
```

- It needs Clang, `clang-tidy` 19 or later and Ninja in `PATH`. On Ubuntu, install `clang`, `clang-tidy` and `ninja-build`. On Ubuntu 24.04, install `clang-19` and `clang-tidy-19`, and put `/usr/lib/llvm-19/bin` first in `PATH`. On Windows, install LLVM and Ninja, or use the MinGW-w64 packages.
- It uses `EMP_DEPS_DIR` from the environment at its first run. The dependencies supply only headers, thus it does not build them.
- It checks only changed files again. The result is in `build/code-rules`.

`docs/code-rules.md` lists the rules and describes how to obey them.

## Change a shader

The shaders are in `src/<module>/shaders`. Their compiled form is C data in `src/<module>/shaders/generated`, which is a part of the repo. Thus a build needs no shader compiler. After a change in a shader, run this command and commit the shader together with its C data:

```sh
cmake -P tools/shaders/compile.cmake
```

- It needs `glslc` from the Vulkan SDK 1.4.370.0. A different version gives different C data, thus the script accepts only this one. It looks in `PATH` and in the folder of the `VULKAN_SDK` variable. For a different place, add `-D GLSLC=<path>` before `-P`.
- A CI job compiles the shaders again and fails if the C data is different. `-D CHECK=ON` before `-P` does the same check.
- A new shader needs no entry in a list. `box.vert` gives the file `box_vert.h` with the array `box_vert`.
- A shader that only a test uses is in `src/<module>/tests/shaders`.

## Change a public header or a build option

`docs/api-guide.md` has lists of the public functions, fields and values, and of the build options for an app. After a change in a public header or an option, run this command and commit the page together with the change:

```sh
cmake -P tools/api-guide/update.cmake
```

- It needs only CMake. It changes only the lists, which are between the comments `<!-- list: ... -->` and `<!-- end -->`. Do not edit them.
- The test `docs_api_guide` fails if a list is old. `-D CHECK=ON` before `-P` does the same check without a build.
- A new header gets a list at the end of the page. Move the list to its subject, and write a short example for a new component.
- The page must have 30,000 bytes or less, because a coding agent reads it at one time. The test `docs_facts` checks this.
- After a merge conflict in a list, keep one of the two sides and run the command again.

## Build options

| Option | Meaning |
| --- | --- |
| `EMP_BUILD_TESTS` | Build the testkit and the tests of Empennage |
| `EMP_BUILD_EXAMPLES` | Build the examples |
| `EMP_BUILD_BENCHMARKS` | Build the benchmark. See `docs/benchmark.md`. |
| `EMP_BUILD_DEVTOOLS` | Build the devtools module |
| `EMP_BUILD_MCP` | Build the MCP server for coding agents and its program `empennage_mcp`. It needs `EMP_BUILD_DEVTOOLS`. See `docs/mcp.md`. |
| `EMP_WARNINGS_AS_ERRORS` | Stop at a warning in Empennage code |
| `EMP_BUILD_TESTKIT` | Build only the testkit, for the tests of an app. The default is off, and `EMP_BUILD_TESTS` turns it on. See `docs/testing-apps.md`. |
| `EMP_RENDERER_VULKAN`, `EMP_RENDERER_SOFTWARE` | Build the Vulkan renderer and the software renderer. The default of both is on, also in an app. See "Build with one renderer". |
| `EMP_FONT` | The font in the library: `full` (the default), `latin` or `none`. See "Select the font". |
| `EMP_TEST_VULKAN` | Also run the tests on the Vulkan renderer. The default is off, but a build without the software renderer always has it. `docs/testing.md` describes what the computer needs. |
| `EMP_BUILD_FUZZERS` | Build the fuzz tests. It needs Clang and `EMP_SANITIZE`. The default is off. |
| `EMP_SANITIZE` | Sanitizers for GCC and Clang on Linux, for example `address,undefined` |
| `EMP_DEPS_DIR` | Folder with local copies of the dependencies |

The first six options are on in this repo and off when an app adds Empennage.

The dependencies get the address sanitizer and the thread sanitizer, but not the undefined behavior sanitizer. In an address sanitizer build, mimalloc reports its blocks to the sanitizer. The leak check does not see mimalloc blocks.

### Build with one renderer

An app that uses only one renderer can leave out the other one. Set the option before you add Empennage:

```cmake
set(EMP_RENDERER_VULKAN OFF)
```

The size of the program of `examples/fetch_content` in a release build, in MB (1,000,000 bytes). The Linux program has no symbols.

| Build | Windows, MSVC 19.52 | Linux, GCC 13.3 |
| --- | --- | --- |
| Both renderers | 2.69 | 3.37 |
| Software renderer only | 2.57 | 3.23 |
| Vulkan only | 2.48 | 2.94 |

- With both options off, CMake stops with an error.
- `EMP_RENDERER_AUTO` uses the renderer of the build. If the app selects the other one, `emp_start` returns `EMP_ERROR_NOT_SUPPORTED`, and the log names the option. Thus `examples/fetch_content`, which selects the software renderer, does not start in a build with Vulkan only. `docs/renderers.md` describes what a build with Vulkan only loses.
- Without the Vulkan renderer, CMake does not download the Vulkan headers.
- Without the software renderer, Empennage sets `LV_USE_DRAW_SW` of LVGL to 0. If your app supplies its own LVGL, set this value in your `lv_conf.h`. If you do not set it, LVGL keeps its software renderer, and the program is larger.
- The benchmark needs both renderers. A build with one renderer does not have it.

`docs/testing.md` describes the tests of these builds.

### Select the font

`EMP_FONT` selects the font in the library. `docs/fonts.md` describes the three values and what an app without Inter must do. The size of the same program with the software renderer only, in MB:

| `EMP_FONT` | Windows, MSVC 19.52 | Linux, GCC 13.3 |
| --- | --- | --- |
| `full` | 2.57 | 3.23 |
| `latin` | 1.93 | 2.59 |
| `none` | 1.69 | 2.35 |

`none` needs `EMP_BUILD_TESTS=OFF`, and it has no benchmark.

## The size of a program

CI builds `examples/fetch_content` three times, with both renderers, with the software renderer only, and with the software renderer only and no font. It compares each size with `tools/size/limits.cmake`. To do the same on Windows:

```sh
cmake -S examples/fetch_content -B build/hello -D FETCHCONTENT_SOURCE_DIR_EMPENNAGE=.
cmake --build build/hello --config Release
cmake -D NAME=windows-msvc -D PROGRAM=build/hello/Release/hello.exe -P tools/size/check.cmake
```

- For the software renderer only, add `-D EMP_RENDERER_VULKAN=OFF` to the first command and use `NAME=windows-msvc-software`. To leave out the font too, also add `-D EMP_FONT=none` and use `NAME=windows-msvc-software-no-font`. The limit of this program on Windows is 1.8 MB, as the spec of version 1.1 says.
- If the program is too large, find the cause first. With MSVC, add `-D CMAKE_EXE_LINKER_FLAGS_RELEASE=/MAP` to the first command. The file `hello.map` then names each function.
- Increase a limit only for a feature that each app needs, and give the reason in the commit. Decrease it after a change that makes the program smaller.
- ADR-0007 names the parts of the dependencies that Empennage removes.

## Dependencies

`cmake/EmpPins.cmake` names the commit of each dependency. CMake downloads that commit from GitHub.

### Local copies

To build without a download, make a folder with these subfolders: `lvgl`, `sdl3`, `freetype`, `mimalloc` and `vulkan_headers`. Then set the environment variable `EMP_DEPS_DIR` or the CMake option with the same name:

```sh
cmake --preset linux-gcc-debug -D EMP_DEPS_DIR=/path/to/deps
```

- CMake keeps the value in the build folder. A later change of the environment variable has no effect there.
- Many build folders can use the same copies, because a build does not write to them.
- CMake shows a warning if a copy is a git checkout of a different commit.

To replace one dependency only, use `FETCHCONTENT_SOURCE_DIR_<NAME>`. The names are `LVGL`, `SDL3`, `FREETYPE`, `MIMALLOC` and `VULKAN_HEADERS`. This value has priority over `EMP_DEPS_DIR`. The CI job for the newest LVGL code uses it.

## Use Empennage in an app

An app adds the source code of Empennage as a folder, or CMake downloads it with FetchContent. The [README](../README.md#add-empennage-to-an-app) shows FetchContent. This is the way with a folder:

<!-- code: part of examples/subdirectory/CMakeLists.txt -->
```cmake
# In your app, this can be a git submodule, for example third_party/empennage.
set(EMPENNAGE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH "Folder with the source code of Empennage")
add_subdirectory("${EMPENNAGE_DIR}" empennage)

add_executable(counter main.c)
set_target_properties(counter PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_link_libraries(counter PRIVATE empennage::empennage)
```

The folders `examples/starter`, `examples/fetch_content`, `examples/subdirectory` and `examples/app_with_test` are projects of their own and not a part of this build. To build `examples/fetch_content` with your local copy, run this command in the root folder of the repo:

```sh
cmake -S examples/fetch_content -B build/hello -D FETCHCONTENT_SOURCE_DIR_EMPENNAGE=.
```

The libraries `empennage::devtools` and `empennage::testkit` are separate. An app gets them with `EMP_BUILD_DEVTOOLS` and `EMP_BUILD_TESTKIT`. `examples/app_with_test` is an app with a test.

### Integer or float coordinates

Empennage sets `LV_USE_FLOAT` of LVGL to 1. The points of lines and triangles and the angles of arcs (`lv_value_precise_t`) are then `float` values. LVGL itself has the default 0, with integers.

- With integers, the tip of a slow needle in a gauge moves in visible steps. With floats, it moves smoothly with the Vulkan renderer. The software renderer rounds the values in both cases.
- LVGL also calculates the letters of an `lv_arclabel` with exact angles. The distances between the letters are then even.
- The example `examples/fetch_content` is 2.5 KB larger. A measurement with 1,000 lines, triangles or arcs in each frame showed no difference in the draw time.
- MSVC gives the warning C4244 if an app writes an `int32_t` variable into such a value. Add a cast to `lv_value_precise_t`.

To use integers, set the value for the target `lvgl` after you add Empennage. The app and Empennage then get the same value:

```cmake
target_compile_definitions(lvgl PUBLIC LV_USE_FLOAT=0)
```

An app that supplies its own LVGL selects the value in its `lv_conf.h`. Empennage works with both.

### Supply your own LVGL or SDL3

Empennage does not add a dependency if its target exists. Make the target before you add Empennage:

| Dependency | Target |
| --- | --- |
| LVGL | `lvgl::lvgl` or `lvgl` |
| SDL3 | `SDL3::SDL3` |
| FreeType | `Freetype::Freetype` or `freetype` |
| mimalloc | `mimalloc-static` |
| Vulkan headers | `Vulkan::Headers` |

Without the build option `FT_CONFIG_OPTION_SUBPIXEL_RENDERING`, your FreeType makes subpixel text with small errors. `docs/fonts.md` describes them.

Your LVGL must obey these rules:

- It is version 9.6.1 or later.
- Its `lv_conf.h` sets `LV_USE_DRAW_SW` to 0 only if the option `EMP_RENDERER_SOFTWARE` is off.
- It is a static library.
- Its `lv_conf.h` sets `LV_USE_STDLIB_MALLOC` to `LV_STDLIB_CUSTOM`. Empennage then supplies the memory functions. `config/lv_conf.h` is the configuration that Empennage uses.
- Its `lv_conf.h` sets `LV_USE_SDL` and `LV_USE_DRAW_SDL` to 0, or does not set them. The build stops if one of them is on, because this code of LVGL needs SDL2.
- Its `lv_conf.h` sets `LV_DRAW_LAYER_SIMPLE_BUF_SIZE` to `(128 * 1024 * 1024)`. An app with a smaller value works, but a large widget with `opacity` is slow: LVGL draws the widget in many strips. A widget with 1920 x 1080 pixels has 360 strips with the default value of LVGL. The value must be 4 bytes or more for each pixel in the width of the largest window.

Do not link SDL2 (or `sdl2-compat`) and SDL3 into one program. Both have public functions with the same names and different arguments, for example `SDL_CreateRenderer`. The linker gives no warning, and the order of the libraries selects the function. The program can then crash. Empennage needs SDL3, thus remove SDL2 from the app. The build cannot find an app that links SDL2 itself: it examines only the configuration of LVGL.

`tests/consumer` is a full example, and CI builds it.

## Memory

LVGL and Empennage allocate through mimalloc. The `malloc` of the app does not change. Code in a module uses `emp_internal/memory.h` of the core module, not `malloc`.

## Modules

Each module has one folder in `src/`. The folder `src/start` puts the modules together. `docs/modules.md` describes the interfaces between the modules.

| Path in `src/<module>/` | Content |
| --- | --- |
| `CMakeLists.txt` | The build list |
| `include/empennage/` | Public headers. An app includes them as `<empennage/<name>.h>`. |
| `internal/emp_internal/` | Headers for other modules. A module includes them as `<emp_internal/<name>.h>`. |
| Other files | Sources and private headers. Other modules cannot see them. |
| `tests/CMakeLists.txt` | The test list |

The build list names the sources, the modules whose headers the module can include, and the dependencies that it can call:

```cmake
emp_add_module(gpu
  SOURCES
    emp_gpu_device.c
  DEPENDS core platform
  LIBRARIES Vulkan::Headers)
```

A module that does not list SDL3 or the Vulkan headers cannot include them. A module without sources is permitted.

The test list has one entry for each test program. The program passes if `main` returns 0. `empennage/testkit.h` has the check functions. `docs/testing.md` describes how to write a test and how to update golden images.

```cmake
emp_add_test(gpu_memory
  MODULE gpu
  SOURCES test_memory.c
  INTERNALS gpu)
```

A test that opens a window of the system also has the word `WINDOW`. `docs/testing.md` describes these tests.

`INTERNALS` gives the test the internal headers of a module. Use it only for the exceptions to the main test seam in the spec, and for the core module.

If a test calls `emp_check_skip`, its exit code is 77 and CTest shows it as skipped.

Another entry proves that the compiler rejects wrong code. The source has the comment `/* expect an error */` on the wrong line, and all other lines are correct:

```cmake
emp_add_compile_error_test(style_color_in_number
  MODULE style
  SOURCE compile_error/color_in_number.c)
```

For an `#error` in a source file of a module, use `DEFINITIONS` and `TEXT` and no comment. `src/core/tests/CMakeLists.txt` has an example.

Tests of the build are in `tests/`, examples are in `examples/`, and the benchmark is in `benchmarks/`. `tests/headers` compiles each public and internal header alone, as a part of each build.

`examples/gallery` is an app that shows each component. Its program is `example_gallery`. With the devtools, F12 opens the inspector. With the MCP server, a coding agent can see it, change it, click and type in it.

## CI

`.github/workflows/ci.yml` runs on pushes to `main` and `ticket/**`, and on pull requests to `main`. It uses the presets above. One job checks the code rules on both systems. One job runs the tests with the label `vulkan` on the software Vulkan driver of Mesa, with the validation layers. It fails if there is no such test. Two jobs build and test Empennage with only one of the two renderers. One job compares the shaders with their C data. The job for the newest LVGL code can fail without a failure of the workflow. A job with a failed test uploads the images of the test. The Linux jobs run the tests with `xvfb-run`, because some tests open a window. One job runs these tests on Wayland with `.github/run-wayland.sh`. `docs/testing.md` describes what each job proves. The `Example` jobs build each example as an app does, on a computer without shader tools. They start the app and close its window. The jobs of `examples/app_with_test` and `examples/starter` also run the test of the app, and `ctest` must list only this test. The job of `examples/starter` first copies the folder out of the repo, and it uses the debug build, which has the MCP server.

The first job, `Plan`, decides what must run. `.github/plan.sh` describes the rules:

- **All jobs** run for new code, and also if `Plan` fails or cannot read the GitHub API.
- **A change of only `*.md` files in `docs/` or in the root folder** runs the code rules and the tests that read the documents.
- **A tree that passed in a different run during the last 7 days**, for example in the pull request before a merge, runs no test again. On `main`, the jobs with a cache still build, because only `main` fills the caches. To run all tests, start the run again.

The jobs use a cache to be faster:

- **Compiler cache:** `ccache` keeps the result of each compiler call. A changed source file, header, option or compiler version gives a new compiler call. `ccache` does not keep a call that fails, and a warning is an error here, thus the cache cannot hide a warning.
- **Dependencies:** a folder for `EMP_DEPS_DIR` from `.github/get-dependencies.sh`. A change in `cmake/EmpPins.cmake` makes a new one. The `Example` jobs and the jobs for an app with its own LVGL download the dependencies with CMake.
- Only a run on `main` saves the caches, and all other runs read them. To build without the caches, delete them on the page "Actions" of the repo, then start the run again.
- The two release jobs use the commands of this page without other options. The other jobs turn off the precompiled header of SDL3. `windows-msvc-debug` also uses Ninja and puts the debug information into the object files, because the compiler cache cannot read a PDB.
