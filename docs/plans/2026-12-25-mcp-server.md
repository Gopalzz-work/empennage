# MCP server - plan

Status: approved by the maintainer on 2026-12-25.

Spec: `docs/specs/2026-12-25-mcp-server.md` · ADR: `docs/adr/0009-mcp-server-in-two-parts.md` · Branch: `feat/mcp-server`

## What the code showed

1. **`emp_style_remove` compares only the values, not the name** (`src/style/emp_style_shared.c:33`). If a preview is equal to a style of the app, its removal would remove the style of the app. Thus `set_style` refuses such a style. (Task 5)
2. **There is one input filter for all windows,** and the inspector uses it. Thus the selection comes from the inspector. (Task 4)
3. **The PNG writer exists only for tests** and writes only files. The screenshot needs PNG data in memory. (Task 4)
4. **`emp_style_value_text.c` has the names of all tokens and keywords.** The reader of `set_style` uses the same tables. (Task 5)
5. **A separate library has no place in the stop order.** `emp_stop` does not know it, thus the thread needs an internal hook of the platform module. (Task 7)

## Files

| File | Responsibility |
| --- | --- |
| `src/core/emp_json.c`, `src/core/internal/emp_internal/json.h` | The JSON reader, moved from `src/theme` |
| `src/core/emp_json_write.c` (new) | The JSON writer, into a buffer with a limit |
| `src/platform/emp_local_socket.c`, `internal/emp_internal/local_socket.h` (new) | Unix domain sockets on both systems, with a time limit and a cancel |
| `src/platform/emp_thread.c`, `internal/emp_internal/thread.h` (new) | Starts and joins a thread with SDL3 |
| `src/platform/emp_png_file.c` | Also writes a PNG image to memory |
| `src/style/emp_style_read.c` (new) | Sets one field of a style from its name and a text |
| `src/devtools/internal/emp_internal/inspector.h` (new) | The selected widget, for the module `mcp` |
| `src/mcp/include/empennage/mcp.h` (new) | `emp_mcp_start`, `emp_mcp_stop` |
| `src/mcp/mcp_private.h` (new) | The interfaces between the files below |
| `src/mcp/emp_mcp_tools.c` (new) | The table of tools with their schemas. The app and the program use it. |
| `src/mcp/emp_mcp_widgets.c` (new) | Numbers for widgets |
| `src/mcp/emp_mcp_read_tools.c` (new) | The tools that only read |
| `src/mcp/emp_mcp_preview.c` (new) | The preview changes and their tools |
| `src/mcp/emp_mcp_server.c` (new) | The thread and the socket in the app |
| `src/mcp/program/` (new) | `empennage_mcp`: the MCP protocol and the search for apps |
| `src/mcp/tests/` (new) | The tests and the test client |
| `tests/fuzz/fuzz_json.c` (new) | The fuzz test of the reader |

## Interfaces

```c
/* mcp.h */
/* Accepts tool calls of a coding agent until emp_stop. name is the name of the app in list_apps. */
emp_result_t emp_mcp_start(const char *name);
emp_result_t emp_mcp_stop(void);

/* mcp_private.h */
typedef struct emp_mcp_tool {
    const char *name;
    const char *description;
    const char *schema; /* JSON Schema of the arguments */
    bool only_reads;    /* MCP: readOnlyHint */
} emp_mcp_tool_t;
```

On the socket, each message is one line of JSON.

## Part A: the tools

**State on 2026-12-25:** complete. Three points are different from the text below:

- `mcp.h` with `emp_mcp_start` comes in part B, because it has no use without the connection.
- `tests/consumer` has no new test. The test `no_devtools` now also looks for the MCP server.
- The preview can also set `bg.opacity` and `bg.mix`, as in C.
- Fact 1 has a different solution: `emp_style_remove_named` also compares the name. Thus `set_style` refuses no equal style.

### Task 1: JSON in the core module
- **Test first:** `core_json_write`: control characters, quotation marks, invalid UTF-8, a full buffer. The reader reads each output. `fuzz_json` is new. The move of the reader has no new test, because the theme tests protect it.
- **Done when:** `ctest -R core_json_write` and `ctest -L theme` pass, and `fuzz_json` runs 60 seconds without an error.

### Task 2: the module exists, and an app without it does not change
- **Files:** `src/mcp/CMakeLists.txt`, `mcp.h`, `CMakeLists.txt`, `tests/consumer`
- **Test first:** `no_mcp` in `tests/consumer`, as `no_devtools`.
- **Done when:** the test and the size check pass. `EMP_BUILD_MCP` is on only for a build of this repo.

### Task 3: numbers for widgets, the tree and the theme
- **Tools:** `get_widget_tree`, `get_theme`
- **Test first:** `mcp_tree`: a deleted widget gives an error, and a new widget at the same address gets a new number. A tree with more than 500 widgets is cut, and the result says so. The argument `widget` selects a smaller tree.
- **Done when:** `ctest -R mcp_tree` passes.

### Task 4: the agent sees what the inspector sees
- **Tools:** `get_selected_widget`, `describe_widget`, `get_screenshot`
- **Test first:** `mcp_describe`: for each component, the values and sources are equal to `emp_style_describe` and to the panel of the inspector. `mcp_screenshot`: the PNG data, read again, is equal to the frame, and an open inspector is not on it. A side longer than 1,600 pixels makes the image smaller.
- **Done when:** both tests pass with both renderers.

### Task 5: preview styles
- **Tools:** `set_style`, `remove_preview`
- **Test first:** `style_read`: each field of `style_fields.inc` accepts its names and numbers, and an unknown name gives an error with this name. `mcp_preview_style`: after the removal, the image is equal to the image before. A style that the widget already has is refused, and the style of the app stays.
- **Done when:** both tests pass.

### Task 6: preview widgets
- **Tool:** `create_widget` for a container, label, button, checkbox, switch, slider, select, tabs, text input and table. Not for a dialog.
- **Test first:** `mcp_preview_widget`: each type, an unknown type, a deleted parent, and a removal in each order.
- **Done when:** the test passes.

## Part B: the connection

**State on 2026-12-25:** complete, except the manual check. Three points are different from the text below:

- Each tool call has its own connection. Thus a restart of the app needs no other code.
- A cancel sends a byte through a socket pair. It does not close the socket, because the other thread uses it.
- The program also waits up to 5 seconds for a selected app if other apps run.

### Task 7: a tool call through the socket
- **Files:** `emp_local_socket.c`, `emp_thread.c`, `emp_mcp_server.c`, and the stop hook in `emp_platform.c`
- **Test first:** `platform_local_socket`: a message in pieces, a message above the limit, a cancel during a wait. `mcp_server`: a call from a second thread, a blocked UI thread, a wrong version, and `emp_stop` during a call. `mcp_idle`: no CPU time without a call.
- **CI:** add `platform_local_socket` and `mcp_server` to the test list of `linux-clang-tsan`.
- **Done when:** the tests pass 20 times one after the other under load, and the thread sanitizer reports nothing.

### Task 8: the program `empennage_mcp`
- **Test first:** `mcp_program`: a test client starts the program and a test app. It uses both protocol versions, calls each tool, restarts the app between two calls, and runs two apps at the same time. It also tests no app, an old socket file, an unknown method and invalid JSON.
- **Done when:** the test passes on Windows and in CI on Linux.

### Task 9: the gallery and the documents
- **Files:** `examples/gallery/main.c`, `.mcp.json` (new), `docs/mcp.md` (new), `docs/modules.md`, `docs/build.md`, `docs/testing.md`, `docs/roadmap.md`, `CHANGELOG.md`, `CLAUDE.md`
- **Done when:** the full test suite, the docs tests and the code rules pass.
- **Manual check:** the four steps of "Example" in the spec, on Windows and on Linux.

## Trace to the acceptance criteria

| Criterion | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Task | 8 | 8 | 3, 5, 7, 8 | 8 | 4 | 5, 6 | 2 | 7 | 1, 7 | 9 |

## Risks and rollback

| Risk | Answer |
| --- | --- |
| Task 7 is the riskiest one: a waiting thread can block `emp_stop` | A cancel closes the socket, and each wait has a time limit. The library is separate, thus a revert of part B changes no app. |
| Unix domain sockets behave differently on Windows | Task 7 tests them first. If they fail, use a named pipe on Windows behind the same header. |
| The move of the JSON reader breaks theme files | It is a separate commit. Revert it. |
| A preview is weaker than a local LVGL style or a hover block | `set_style` returns the final values, thus the agent sees that nothing changed |

This plan cannot prove the behavior on Wayland, or on an NVIDIA or Intel GPU.

## Order

Part A, a review and a draft PR. Then part B, a review and a draft PR. Then the manual check.
