/* The names and the arguments of all tools. The app and the program empennage_mcp use them, thus this header knows no LVGL. */

#ifndef EMP_MCP_TOOLS_PRIVATE_H
#define EMP_MCP_TOOLS_PRIVATE_H

#include <stdbool.h>
#include <stddef.h>

enum { EMP_MCP_ARGUMENTS_MAX = 12 };

typedef enum emp_mcp_type {
    EMP_MCP_WIDGET, /* the number of a widget */
    EMP_MCP_TEXT,
    EMP_MCP_NUMBER,
    EMP_MCP_BOOL,
    EMP_MCP_TEXTS, /* a list of texts */
    EMP_MCP_STYLE  /* an object with the fields of emp_style_t */
} emp_mcp_type_t;

typedef struct emp_mcp_argument {
    const char *name; /* NULL: the end of the list */
    emp_mcp_type_t type;
    bool is_required;
    const char *description;
} emp_mcp_argument_t;

typedef struct emp_mcp_tool {
    const char *name;
    const char *description;
    bool only_reads; /* The tool changes nothing in the app. */
    emp_mcp_argument_t arguments[EMP_MCP_ARGUMENTS_MAX];
} emp_mcp_tool_t;

/* Returns NULL after the last tool. */
const emp_mcp_tool_t *emp_mcp_tool_at(size_t index);

/* Returns NULL if there is no tool with this name. */
const emp_mcp_tool_t *emp_mcp_find_tool(const char *name);

/* Returns true if the tool acts as a user of the app. It works only if the app allows it, and it can start a real action. */
bool emp_mcp_is_input_tool(const emp_mcp_tool_t *tool);

#endif
