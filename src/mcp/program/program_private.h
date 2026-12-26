/* The parts of the program empennage_mcp. It runs on one thread and handles one message after the other. */

#ifndef EMP_MCP_PROGRAM_PRIVATE_H
#define EMP_MCP_PROGRAM_PRIVATE_H

#include "message_private.h"

#include <emp_internal/local_socket.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- emp_mcp_app.c: the apps that run now --- */

typedef enum emp_mcp_app_state {
    EMP_MCP_APP_READY,
    EMP_MCP_APP_BUSY,         /* The app runs, but it does not answer. */
    EMP_MCP_APP_OTHER_VERSION /* The app has a different version of Empennage. */
} emp_mcp_app_state_t;

typedef struct emp_mcp_app {
    uint32_t process;
    char name[EMP_MCP_APP_NAME_SIZE]; /* empty if the app does not answer */
    int version;
    emp_mcp_app_state_t state;
} emp_mcp_app_t;

/* Finds the apps of this user and returns their count. selected is the name or the process number of an app, or an empty text for
 * all apps. If the selected app does not run, the function waits up to 5 seconds for it, because the developer can start it again
 * at this moment. */
size_t emp_mcp_find_apps(const char *selected, emp_mcp_app_t apps[EMP_LOCAL_SERVERS_MAX]);

typedef struct emp_mcp_reply {
    char error[1024]; /* sentences for the agent, or an empty text */
    char *text;       /* the message of the app. The caller releases it with emp_free. */
    size_t length;
    emp_mcp_app_t app; /* the app that answered */
} emp_mcp_reply_t;

/* Calls a tool in the app. selected is the argument "app" of the agent: the name or the process number, or an empty text.
 * arguments is one JSON object. */
void emp_mcp_call_app(const char *selected, const char *tool, const emp_mcp_item_t *arguments, emp_mcp_reply_t *reply);

/* --- emp_mcp_schema.c: the list of the tools for the agent --- */

/* Writes an array with the name, the description and the JSON Schema of each tool. */
void emp_mcp_write_tools(emp_json_writer_t *json);

/* The tool that this program runs itself */
extern const char emp_mcp_list_apps[];

/* The argument that this program removes from each call */
extern const char emp_mcp_app_argument[];

#endif
