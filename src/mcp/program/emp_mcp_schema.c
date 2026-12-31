#include "program_private.h"

#include "tools_private.h"

const char emp_mcp_list_apps[] = "list_apps";
const char emp_mcp_app_argument[] = "app";

static const emp_mcp_tool_t list_apps = {
    emp_mcp_list_apps,
    "Lists the running apps that a coding agent can use, with their names and process numbers.",
    true,
    {{0}},
};

static const emp_mcp_argument_t app_argument = {
    emp_mcp_app_argument, EMP_MCP_TEXT, false,
    "The name or the process number of an app from list_apps. It is necessary only if more than one app runs."};

static void write_member(emp_json_writer_t *json, const char *key, const char *text)
{
    emp_json_write_key(json, key);
    emp_json_write_text(json, text);
}

static void write_argument(emp_json_writer_t *json, const emp_mcp_argument_t *argument)
{
    static const char *const types[] = {
        [EMP_MCP_WIDGET] = "integer", [EMP_MCP_TEXT] = "string", [EMP_MCP_NUMBER] = "number",
        [EMP_MCP_BOOL] = "boolean",   [EMP_MCP_TEXTS] = "array", [EMP_MCP_STYLE] = "object",
    };
    emp_json_write_key(json, argument->name);
    emp_json_write_object(json);
    write_member(json, "type", types[argument->type]);
    if (argument->type == EMP_MCP_TEXTS) {
        emp_json_write_key(json, "items");
        emp_json_write_object(json);
        write_member(json, "type", "string");
        emp_json_write_object_end(json);
    }
    write_member(json, "description", argument->description);
    emp_json_write_object_end(json);
}

static void write_schema(emp_json_writer_t *json, const emp_mcp_tool_t *tool)
{
    emp_json_write_object(json);
    write_member(json, "type", "object");
    emp_json_write_key(json, "properties");
    emp_json_write_object(json);
    for (size_t i = 0; i < EMP_MCP_ARGUMENTS_MAX && tool->arguments[i].name != NULL; i++) {
        write_argument(json, &tool->arguments[i]);
    }
    if (tool != &list_apps) {
        write_argument(json, &app_argument);
    }
    emp_json_write_object_end(json);
    emp_json_write_key(json, "required");
    emp_json_write_array(json);
    for (size_t i = 0; i < EMP_MCP_ARGUMENTS_MAX && tool->arguments[i].name != NULL; i++) {
        if (tool->arguments[i].is_required) {
            emp_json_write_text(json, tool->arguments[i].name);
        }
    }
    emp_json_write_array_end(json);
    emp_json_write_key(json, "additionalProperties");
    emp_json_write_bool(json, false);
    emp_json_write_object_end(json);
}

static void write_tool(emp_json_writer_t *json, const emp_mcp_tool_t *tool)
{
    emp_json_write_object(json);
    write_member(json, "name", tool->name);
    write_member(json, "description", tool->description);
    emp_json_write_key(json, "inputSchema");
    write_schema(json, tool);
    emp_json_write_key(json, "annotations");
    emp_json_write_object(json);
    emp_json_write_key(json, "readOnlyHint");
    emp_json_write_bool(json, tool->only_reads);
    /* A preview changes no file, and remove_preview removes it. But a click can start each action of the app. */
    emp_json_write_key(json, "destructiveHint");
    emp_json_write_bool(json, emp_mcp_is_input_tool(tool));
    emp_json_write_key(json, "openWorldHint");
    emp_json_write_bool(json, false);
    emp_json_write_object_end(json);
    emp_json_write_object_end(json);
}

void emp_mcp_write_tools(emp_json_writer_t *json)
{
    emp_json_write_array(json);
    write_tool(json, &list_apps);
    const emp_mcp_tool_t *tool = emp_mcp_tool_at(0);
    for (size_t i = 1; tool != NULL; i++) {
        write_tool(json, tool);
        tool = emp_mcp_tool_at(i);
    }
    emp_json_write_array_end(json);
}
