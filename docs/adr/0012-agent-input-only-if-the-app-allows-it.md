# A coding agent can click and type only if the app allows it

## Status

Accepted

## Context

The MCP server (ADR-0009) shows the running app to a coding agent, but its spec excluded mouse clicks and keys. Thus the agent cannot open a menu, a dialog or a second page, and it cannot check its own work. The MCP servers of Slint, Flutter and Playwright allow this input.

A click starts the real action of the app, for example a delete or a payment. The agent can make a mistake, or a text in the app can mislead it. Ticket #90 has the question.

## Decision

Version 1.1 gets tools that click, press keys, type and scroll (#93). These rules apply:

1. **Off by default.** `emp_mcp_start` stays as it is and allows no input. A new function starts the server with a descriptor, and only a field of this descriptor allows input. Its value 0 means no input. The agent cannot turn it on.
2. **Visible.** The log of the app says when input is on.
3. **Same access as before.** Only the same user of the computer can connect, and there is no network port.
4. **Only the app.** The input goes to a window of the app, not to the system. No tool reads a file, starts a program or uses the clipboard.
5. **Only what a person can reach.** A tool gets the number of a widget. It returns an error if the widget is hidden, disabled or behind a dialog.
6. **Honest docs.** `docs/mcp.md` says that a click can start a real action, and that an app for customers must not contain the server.

## Alternatives

- **No input**: no new risk. Rejected because the agent then sees only the page that a person opened.
- **On by default**: no extra step. Rejected because an app that already calls `emp_mcp_start` would allow real actions after an update.
- **A question to the developer before each click**: rejected because a test of one form needs many clicks. A coding agent can have its own question before a tool call.

## Consequences

- If the app allows input, each program of the same user that can connect can also click in the app.
- Rule 4 limits the tools, not the app. A click on a button of the app can still delete a file or start a program.
- A developer must use test data while input is on.
