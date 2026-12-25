/* Runs one tool of the MCP server in the app. The connection to the coding agent is not a part of this header. */

#ifndef EMP_INTERNAL_MCP_CALL_H
#define EMP_INTERNAL_MCP_CALL_H

#include <emp_internal/json.h>
#include <stddef.h>
#include <stdint.h>

enum { EMP_MCP_ERROR_MAX = 384 };

/* The result of a tool. If error is an empty text, the tool succeeded. */
typedef struct emp_mcp_answer {
    char error[EMP_MCP_ERROR_MAX]; /* sentences for the agent */
    emp_json_writer_t json;        /* the result as one JSON value */
    uint8_t *png;                  /* the image of a screenshot, or NULL */
    size_t png_size;
} emp_mcp_answer_t;

/* Runs a tool on the UI thread, but not in an event of a widget. arguments is one JSON object. The caller releases the
 * answer with emp_mcp_answer_release. */
void emp_mcp_run(const char *tool, const char *arguments, size_t length, emp_mcp_answer_t *answer);
void emp_mcp_answer_release(emp_mcp_answer_t *answer);

#endif
