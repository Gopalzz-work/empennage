/* What a coding agent does in a test with the program empennage_mcp: it sends MCP messages and reads the answers. Each text has
 * ' in place of ". */

#ifndef EMP_MCP_TEST_PROGRAM_CLIENT_H
#define EMP_MCP_TEST_PROGRAM_CLIENT_H

#include <stdbool.h>
#include <stddef.h>

/* The parameter that each request of the new protocol has */
#define NEW_META "'_meta':{'io.modelcontextprotocol/protocolVersion':'2026-07-28','io.modelcontextprotocol/clientCapabilities':{}}"

/* Starts the program. Returns false if it does not start. */
bool mcp_open(const char *path);

/* Closes the connection. The program must then end without an error. */
void mcp_close(void);

/* Sends one line. */
void mcp_send(const char *message);

/* Sends bytes without a change. */
void mcp_send_text(const char *text, size_t length);

/* Reads the next line. */
void mcp_read(void);

/* The last line that the test read. */
const char *mcp_answer(void);

/* Returns true if the last line contains this text. Otherwise it prints the line. */
bool mcp_has(const char *text);

/* Calls a tool with the new protocol. Returns true if it succeeded. */
bool mcp_call(const char *tool, const char *arguments);

/* As mcp_call, but it shows the error of the tool. */
bool mcp_succeeds(const char *tool, const char *arguments);

/* As mcp_call, with the old protocol. */
bool mcp_call_old(const char *tool, const char *arguments);

#endif
