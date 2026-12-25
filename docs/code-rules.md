# Code rules

These rules apply to all Empennage code: `src/`, `tests/`, `examples/` and `benchmarks/`. They do not apply to the dependencies. They are the Power of Ten rules of Gerard Holzmann, adjusted for a UI framework.

Run all checks with one command:

```sh
cmake -P tools/code-rules/check.cmake
```

| | Rule | Check |
| --- | --- | --- |
| 1 | No `goto` and no recursion. | Tool |
| 2 | Each loop has a fixed upper limit. There are four exceptions: the event loop, the loop of `emp_stop` that waits for other threads in `emp_post`, and in the MCP server the thread that waits for clients and the program that reads the messages of the agent. | Reviewer |
| 3 | No allocation in a steady frame. | Reviewer. The spec also requires a test that counts allocations. |
| 4 | A function has 60 lines or fewer. Data tables are an exception. | Tool |
| 5 | An assertion is necessary where a real invariant exists. | Reviewer |
| 6 | Each variable has the smallest possible scope. | Reviewer |
| 7 | The caller checks each return value. | Tool, and reviewer for `(void)` |
| 8 | Macros are for constants, simple initializers and platform selection only. Exceptions: `examples/tests/run_example.h` replaces the functions of an unchanged `main.c`, and a list in an `.inc` file, such as `gallery_pages.inc` or `style_fields.inc`, makes declarations. | Reviewer |
| 9 | Function pointers are permitted for callbacks and driver tables only. | Reviewer |
| 10 | The code has zero compiler and static analysis warnings. | Tool |
| | Only `src/draw` includes private LVGL headers (ADR-0003). | Tool |

## How to obey the checks

- **Function length:** the check counts all lines from the opening brace to the closing brace, also empty lines and comments. Put a data table outside the function, as a `static const` array. It then has no length limit.
- **Return values:** if a failure has no effect on the caller, write `(void)` before the call. This applies to all functions, also to `memset` and `printf`. A reviewer decides if the `(void)` is correct.
- **The loop of `emp_stop`:** `emp_messages_finish` waits until no thread is in `wake`. After a time limit, it would have to stop SDL3 while a thread uses it, and the app would crash. The wait is short, because `wake` only adds an event to a queue. It has no end only if the app ends one of its threads inside of `emp_post`, for example with `TerminateThread`.
- **LVGL headers:** include `<lvgl.h>`. All other LVGL headers are private to the sources of `src/draw`. The headers in `src/draw/include` and `src/draw/internal` cannot include them, because other modules can include these headers.
- **False alarm:** write `NOLINTNEXTLINE(<check>)` with the reason in a comment. A reviewer must accept it.

## What the checks cannot see

A reviewer must look for these cases:

- Recursion through a function pointer, for example an LVGL event callback that sends the same event
- An ignored return value of a call through a function pointer. The checks find it only if the type is `VkResult`.
- An ignored return value before a comma operator
- Code for a different operating system, for all checks except `goto` and LVGL headers. CI runs the checks on Windows and Linux.
- A source file that is not in a build list, for the same checks. `tests/consumer` is one, because it is a separate project.

## Tools

The checks need Clang, `clang-tidy` 19 or later, CMake and Ninja.

| Check | Tool | Reason |
| --- | --- | --- |
| Function length, return values, static analysis | `clang-tidy` | It understands C types and macros. The settings are in `.clang-tidy`, and an editor with clangd uses the same file. |
| Ignored `VkResult` | Clang warning | `clang-tidy` does not check a call through a function pointer, and Vulkan code uses many. |
| `goto` | Clang tokens | The `goto` checks of `clang-tidy` are for C++ only. A text search also finds comments and strings. |
| Recursion | Clang LLVM output | The recursion check of `clang-tidy` sees only one source file at a time. |
| Private LVGL headers | CMake text search | A search of the `#include` lines is sufficient. |

The script is in CMake, because each contributor already has it. The compiler warnings of MSVC, GCC and Clang are errors in each build, thus the build also checks rule 10.

## Examples

`tools/code-rules/examples` has bad code for each check, and good code that is near the limits. Each run tests the examples first. It stops if a check accepts bad code or rejects good code. If you add or change a check, add an example and its expected message in `check.cmake`.
