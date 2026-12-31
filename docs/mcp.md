# MCP server for coding agents

A coding agent such as Claude Code can see your running app, change it as a preview, and use it if you allow this, through the [Model Context Protocol](https://modelcontextprotocol.io) (MCP). You write "Why is this button too wide?", and the agent reads the styles of the button.

**The agent gets the texts, the images and the log of your app, and sends them to its model provider.** Do not show private data in the app while an agent uses it. Do not give an app with `empennage::mcp` to a customer.

**Do not start the server in an app where a user types a password.** Empennage has no password input yet, and the widget tree shows the content of each text input.

**If you allow input, a click of the agent starts the real action of your app, for example a delete or a payment.** The agent can make a mistake, and a text in the app can mislead it. Input is off until the app allows it. Use test data while it is on.

## Setup

1. Build Empennage with `EMP_BUILD_DEVTOOLS` and `EMP_BUILD_MCP`. Both are off when an app adds Empennage. The build then has the library `empennage::mcp` and the program `empennage_mcp`.
2. Link the app with `empennage::mcp` and `empennage::devtools`, and start both after the window:

<!-- code: in a function -->
```c
/* Include <empennage/devtools.h> and <empennage/mcp.h>. */
if (emp_inspector_start(0) != EMP_OK || emp_mcp_start("My app") != EMP_OK) {
    /* The app continues. The log has the reason. */
}
```

   The agent can then see the app, but it cannot click or type. To allow this, use `emp_mcp_start_with` in place of `emp_mcp_start`. The log then has a warning that input is on.

<!-- code: in a function -->
```c
if (emp_mcp_start_with(&(emp_mcp_desc_t){.name = "My app", .allow_input = true}) != EMP_OK) {
    /* The app continues. The log has the reason. */
}
```

3. Copy the program `empennage_mcp` to a folder outside of the build folder. The agent keeps the program open, and Windows cannot replace an open program at the next build. In this repo, the program is `build/<preset>/src/mcp/program/Debug/empennage_mcp.exe` on Windows and `build/<preset>/src/mcp/program/empennage_mcp` on Linux.
4. Tell the agent where the program is. For Claude Code:

```sh
claude mcp add empennage -- /path/to/empennage_mcp
```

`examples/starter` has these steps already: its debug build has the server, and its target `mcp_program` copies the program. This repo has the file `.mcp.json` for its gallery. Claude Code then starts the program in the environment variable `EMPENNAGE_MCP`, or `empennage_mcp` from `PATH`.

## Use

1. Start the app. You can build and start it again at any time, because the program waits up to 5 seconds for a new app.
2. Press F12 and click a widget. Then write about "this" widget.
3. The agent shows a change as a preview. The source code does not change, and the preview ends with the app.
4. If you agree, the agent writes the change in the C code with the same names, for example `EMP_PRIMARY`.

| Tool | What the agent gets or does |
| --- | --- |
| `list_apps` | The running apps with their process numbers |
| `get_widget_tree` | The components and the texts, one line for each. With `"all": true`, all widgets with their boxes and styles. |
| `get_selected_widget` | The widget that you selected with F12 |
| `describe_widget` | The values of the inspector: the styles and the source of each value |
| `get_theme` | The design tokens |
| `get_screenshot` | An image of a window, without the inspector |
| `set_style` | Changes the style of a widget as a preview |
| `create_widget` | Makes a component or a container as a preview |
| `remove_preview` | Removes one preview or all of them |
| `wait_for` | Waits until the app shows a result, or until the time is over |
| `get_log` | The last messages that Empennage wrote to the log |
| `click` | Clicks a widget. Only if the app allows input, as for the next three tools |
| `press_key` | Gives the focus to a widget and presses a key, for example Enter, Tab or Down |
| `type_text` | Gives the focus to a widget and types a text |
| `scroll` | Turns the mouse wheel above a widget |

The widget tree has one line for each component and each text: the number, the role, the name, the value and the states. The other tools need the number.

```text
4 switch "Dark theme" {"value":false}
5 tabs "Pages"
6 button "Colors"
20 label "Altitude" {"text":"200 ft"}
21 button "Save" disabled
```

- A label with a name that is not its text also has its text.
- `hidden` is one of the states if the widget, or a widget around it, is hidden.
- These arguments make the result smaller:

  | Argument | Result |
  | --- | --- |
  | `widget` | Only this widget and the widgets in it |
  | `role` | Only the widgets with this role, for example `button` |
  | `name` | Only the widgets with this name. A part of the name does not fit. |

- With `"all": true`, the result is JSON with all widgets, also the containers and the inner parts of the components. Use it to find the parent for a new widget, the box of a widget or its styles.
- The list ends after 500 widgets, and the last line then says so.

The value of a component is the same in both forms:

| Component | Value |
| --- | --- |
| Checkbox, switch | `"value":true` or `"value":false` |
| Slider | `"value":40` |
| Text input | `"value":"Ada"`. The states also contain `read_only` and `error`. |
| Select, tabs | `"value":1,"item":"Large"`: the index and the text of the selected item. Without a selection, `"value":null`. |
| Table | `"rows":5000,"selected_row":7`. Without a selection, `"selected_row":null`. |

The first item and the first row have the index 0.

If more than one app runs, the agent selects one with the argument `app`. Without this argument, the result names the app that answered.

### Wait for a result

An agent takes an image too early if the app loads data or shows a transition. `wait_for` waits for one of these conditions:

| `until` | The condition is true if |
| --- | --- |
| `exists` | A visible widget has the `role` and the `name`. One of the two is sufficient. |
| `gone` | No visible widget has them |
| `value` | A visible widget has them and the `value` |
| `no_transition` | No transition of a style runs in the app. An animation that the app made with LVGL does not count. |

- **Hidden widgets:** a hidden widget, or a widget in a hidden one, does not exist for this tool. The search in `get_widget_tree` finds it.
- **`value`** is always a text: `"true"` for a checkbox or a switch, `"40"` for a slider, the content of a text input, the text of the selected item of a select or tabs, the number of rows of a table, or the text of a label.
- **`milliseconds`** is the longest time of the wait, from 0 to 8000. The default is 8000. If the UI thread was busy before the tool started, the wait is shorter, because a call has 10 seconds in total.
- **The answer** has the `condition` and the `result`: `condition_true` or `time_over`. It also has the time of the wait, and the number and the value of the widget if one is visible:

```json
{"condition":"value","result":"time_over","milliseconds":3000,"widget":12,"value":false}
```

- The tool does not block the UI thread. The app draws and accepts input during the wait. The tool looks every 20 milliseconds, thus it can miss a shorter state.
- **All other calls to this app wait** until `wait_for` ends, also the calls of a different agent. During this time, `list_apps` shows the app without its name, and only its process number selects it.

### The log

Empennage writes the reason for each wrong call to the log. `get_log` returns these messages:

```json
{"messages":[{"number":2,"level":"error","text":"A button needs a parent, for example the screen of a window."}],"lost":0,"last":2}
```

- **New messages:** with the argument `after`, the result has only the messages after this number. The agent uses `last` of the result for its next call. The numbers start again when the app starts.
- **Level:** `error` returns only errors, and `warning` returns errors and warnings. Without this argument, the result has all levels.
- **Limit:** the app keeps the last 200 messages, in approximately 100 KB of memory. `lost` is the number of messages after `after` that are not there any more.
- The app keeps messages only while the server runs. Messages before `emp_mcp_start`, for example those of `emp_start`, are only in the log of the app.
- The output that the app writes itself, for example with `printf`, is not in the result.

### Input

The app gets the same events as from a user. The agent names a widget by its number and not by a position. If the widget is outside of the visible part of a page or a list, it scrolls into view first. Each answer has the number of the widget and its new value, or `"deleted":true` if the action deleted the widget. `scroll` also returns the distance in logical pixels.

A tool returns an error and does nothing if a user cannot reach the widget:

| Error | Cause |
| --- | --- |
| This app does not allow input from an agent | `allow_input` of `emp_mcp_desc_t` is not set |
| The widget is hidden | The widget, a widget around it or its screen is not visible |
| The widget is disabled | A user cannot use the widget now |
| The widget is behind a dialog, or behind an open list | The answer names the dialog or the list. The agent must use or close it first. |
| A different widget covers the center | A user would click the other widget |
| A different widget is in the center | The agent named a container, and a click would press for example a button in it |
| The widget moved away from the mouse | The app moved the widget when the mouse came. The tool repeats all checks before the press or the wheel. |
| The inspector is open | The inspector gets the mouse. Close it with F12. |

## Problems

| Message | Cause |
| --- | --- |
| No app runs | The app does not run, or it did not call `emp_mcp_start`. Look for an error in the log of the app. |
| The app does not answer | A debugger stopped the app, or its UI thread was busy for more than 10 seconds. |
| Build both from the same version | `empennage_mcp` is an old copy. Copy the new program, then start the agent again. |

## Security

- The app opens a Unix domain socket, and no network port. A web page or a different computer cannot connect.
- The socket is in `%LOCALAPPDATA%\empennage-mcp` on Windows and in `/tmp/empennage-mcp-<user number>` on Linux. Only the same user can open this folder. The environment variable `EMP_MCP_FOLDER` selects a different folder for the app and the program. The path must be short, because the path of a socket has 107 bytes or fewer.
- Each program of the same user can connect. If the app allows input, each of them can also click in the app.
- Only the app can allow input. The agent cannot turn it on.
- The input goes only to a window of the app, not to the system.
- No tool reads a file, starts a program or uses the clipboard. `press_key` refuses Ctrl+C, Ctrl+X and Ctrl+V. But a button of the app can do each of these things.
- The log can contain names of the app, for example the path of a font file. Empennage does not write a text that the user typed to the log, thus a password is not there.

## Limits

- Preview widgets do nothing if the agent or a user clicks them.
- The agent has only the left mouse button. It cannot drag, and it cannot click a place in a widget. To move a slider, it uses `press_key`.
- An answer has the value directly after the event. If the app needs more time, the agent calls `wait_for`.
- An app has one server, which handles one call after the other. A `wait_for` can thus delay the next call by up to 8 seconds.
- The program supports MCP `2026-07-28` and `2025-11-25`.

## An app without the server

The library `empennage` contains no code of the server if `EMP_BUILD_MCP` is off. The test `no_devtools` in `tests/consumer` proves it. `docs/adr/0009-mcp-server-in-two-parts.md` gives the reason for the two parts.
