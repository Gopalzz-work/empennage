# MCP server - spec (2026-12-25)

Status: approved by the maintainer on 2026-12-25. It replaces the AG-UI panel, which the maintainer selected first and then replaced with MCP.

## Goal

A coding agent such as Claude Code sees the running app and changes it as a preview, through the [Model Context Protocol](https://modelcontextprotocol.io) (MCP).

## Example

1. The developer presses F12 in the app, clicks a button, and writes in Claude Code: "Why is this button too wide?".
2. Claude Code reads the styles of the button. It answers that the style `card` sets `w = EMP_FULL`.
3. The developer writes "Make it as wide as its text, and add a Cancel button". Claude Code shows this in the running app and makes a screenshot.
4. The developer agrees. Claude Code writes the C code, builds the app and starts it again. It then makes a new screenshot.

## How it works

```
Claude Code <-- MCP, stdin and stdout --> empennage_mcp <-- local socket --> the app
```

| Part | Task |
| --- | --- |
| `empennage_mcp` | A small program that Claude Code starts. It speaks MCP and finds the app. |
| `empennage::mcp` | A library in the app. It receives a tool call, runs it and returns the result. |

- **Why two parts:** the app stops at each build, but `empennage_mcp` continues. Thus Claude Code keeps its tools, and the next call finds the new app.
- **Local socket:** each app has a Unix domain socket in a folder of the user. Windows 10 and later has these sockets also. There is no network port, thus a web page or a different computer cannot connect.
- **Threads:** a second thread reads the socket. It sends each call to the UI thread with `emp_post`. Only the UI thread runs tools.
- **Selection:** the inspector selects the widget. Thus `empennage::mcp` uses `empennage::devtools`.

## Tools

| Tool | Changes the app | Result |
| --- | --- | --- |
| `list_apps` | No | The name and the process number of each running app |
| `get_widget_tree` | No | The type, the text, the box, the states and a number for each widget |
| `get_selected_widget` | No | The number of the widget that the inspector selected |
| `describe_widget` | No | The styles and the final values with their sources, as in the inspector |
| `get_theme` | No | The design tokens of the active theme |
| `get_screenshot` | No | A PNG image of a window, without the inspector |
| `set_style` | Preview | Applies a style to a widget, and returns the new final values |
| `create_widget` | Preview | Makes a component or a container |
| `remove_preview` | Preview | Removes one preview change or all of them |

- **Names:** `set_style` uses the field names of `emp_style_t` and the names of `tokens.h`, for example `"bg": "EMP_BLUE_500"`. Thus the agent can copy a preview into C code without a translation.
- **More than one app:** each tool has the optional argument `app`. If two apps run and the argument is missing, the error lists the apps.

## Non-goals

- AG-UI, a chat panel in the app, an agent server and an API key.
- A connection from a different computer, and MCP over HTTP.
- C code from Empennage. The coding agent writes it.
- Mouse clicks and keys from the agent, in the first version of the server. On 2026-12-30, the maintainer decided that version 1.1 adds them, off until the app allows them (#90). [ADR-0012](../adr/0012-agent-input-only-if-the-app-allows-it.md) has the rules.
- Callbacks in preview widgets. A preview button does nothing.
- Use in an app for customers.

## Constraints

- **Language:** C11 and the rules in `docs/code-rules.md`, without a new dependency.
- **Size:** the option `EMP_BUILD_MCP` is off by default for an app. The library `empennage` and the first example do not grow.
- **Protocol:** MCP `2026-07-28`, and `2025-11-25` for older clients.
- **Systems:** Windows and Linux, with both renderers.
- **Release:** after 1.0. The scope of #1 and the tickets #37, #39, #40 and #41 do not change.

## Security and privacy

- **Data:** texts and screenshots of the app go to the coding agent, and thus to its model provider. `docs/mcp.md` says this at the start.
- **Access:** only the same user of the computer can open the socket.
- **Start:** an app must call `emp_mcp_start`. The call writes a log message.
- **Limits of the tools:** no tool uses a file of the user, starts a program or reads the clipboard.
- **Untrusted input:** each message has a size limit, and the reader has a fuzz test.

## Failure behavior

| Case | Result |
| --- | --- |
| No app runs | `empennage_mcp` waits up to 5 seconds, because a build can end at this time. Then the tool returns "No app runs. Start the app, then try again." |
| The app ends during a call | The tool returns an error, and the next call finds the new app |
| The UI thread does not answer in 10 seconds, for example at a breakpoint | The tool returns "The app does not answer." |
| A crashed app left its socket file | `empennage_mcp` ignores the file and removes it |
| Wrong arguments | The tool returns an error that names the argument |
| The app deleted a widget that the agent knows | "The widget does not exist". Its number is never used again. |
| `emp_stop` during a call | The thread ends before the windows close |

## Acceptance criteria

1. A test client starts `empennage_mcp` and calls each tool in a test app, on Windows and Linux.
2. The test client can restart the app between two calls without a restart of `empennage_mcp`.
3. Each case of "Failure behavior" has a test.
4. Both protocol versions work.
5. `describe_widget` gives the same values and sources as the inspector for each component.
6. After `remove_preview`, the image of the app is equal to the image before the preview.
7. An app without `empennage::mcp` contains none of its code, and the size check does not change.
8. An idle app with the library uses no CPU time, and a steady frame allocates nothing.
9. The fuzz test of the JSON reader runs in CI, and the thread sanitizer finds no error.
10. **Manual:** a person completes the four steps of "Example" with Claude Code and the gallery, on Windows and on Linux.
