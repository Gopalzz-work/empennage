/* A coding agent sees and changes the running app. The separate library empennage::mcp has these functions. Do not give an app
 * with this library to a customer: each program of the user can then read the texts, the images and the log of the app. */

#ifndef EMPENNAGE_MCP_H
#define EMPENNAGE_MCP_H

#include <empennage/core.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Accepts the tool calls of a coding agent until emp_stop. The agent connects through the program empennage_mcp, which speaks
 * the Model Context Protocol (MCP). docs/mcp.md describes the setup and the tools.
 *
 * name is the name of the app that the agent sees, with 1 to 63 bytes of UTF-8 text. The library copies it.
 * A tool runs on the UI thread, as a message of emp_post. A tool that waits does not block this thread: a timer runs it again.
 * An idle app uses no CPU time for the server.
 * The agent cannot click or type. emp_mcp_start_with can allow it.
 * If a call returns an error, the log contains the reason, and the app can continue without the server.
 * Returns EMP_ERROR_ALREADY_STARTED if the server runs, and EMP_ERROR_NOT_STARTED while emp_stop runs. */
emp_result_t emp_mcp_start(const char *name);

typedef struct emp_mcp_desc {
    const char *name; /* as in emp_mcp_start */

    /* The agent can click, press keys, type and scroll in the app, as a user. A click starts the real action of the app, for
     * example a delete or a payment. Each program of the same user that can connect can do this. Use test data. The log
     * contains a warning while this is on. */
    bool allow_input;
} emp_mcp_desc_t;

/* As emp_mcp_start, with more settings. Returns EMP_ERROR_INVALID_ARGUMENT if desc is NULL. */
emp_result_t emp_mcp_start_with(const emp_mcp_desc_t *desc);

/* Stops the server. The previews of the agent stay. It has no effect if the server does not run. */
emp_result_t emp_mcp_stop(void);

#ifdef __cplusplus
}
#endif

#endif
