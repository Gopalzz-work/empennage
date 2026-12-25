# An MCP server in two parts

## Status

Accepted

## Context

A coding agent must see and change the running app (`docs/specs/2026-12-25-mcp-server.md`). A developer of a C app builds and restarts it many times in one hour. Claude Code tries a dropped HTTP server five times with longer and longer delays, and then marks it as failed.

## Decision

Claude Code starts a small C program, `empennage_mcp`, and speaks MCP with it through stdin and stdout. The program sends each tool call to the app through a Unix domain socket in a folder of the user. The library `empennage::mcp` in the app runs the tool.

The JSON reader of the theme module moves to the core module, because both modules need it.

## Alternatives

- **An HTTP server in the app**: one part less. Rejected because the tools disappear at each restart, and because a local port needs protection against web pages.
- **AG-UI with a panel in the app**: the first choice of the maintainer. Replaced because it needs a panel, an agent server and a separate access to a model. MCP uses the coding agent that the developer already has.
- **The official MCP SDKs**: there is none for C that we know. The program needs only a small part of the protocol.

## Consequences

- No new dependency and no network port.
- The developer needs `empennage_mcp` and a configuration of the coding agent.
- A new version of MCP can need a change of `empennage_mcp`, but not of the app.
- The program and the app must come from the same version of Empennage. The first message on the socket checks this.
