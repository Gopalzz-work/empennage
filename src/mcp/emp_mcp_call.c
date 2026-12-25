/* Finds the function of a tool, checks the arguments and reads them. */

#include "mcp_private.h"

#include <emp_internal/core.h>
#include <emp_internal/memory.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

enum {
    ANSWER_MAX = 1024 * 1024, /* bytes of JSON */
    NAME_SIZE = 64
};

typedef struct handler {
    const char *name;
    void (*run)(emp_mcp_call_t *call);
} handler_t;

static const handler_t handlers[] = {
    {"get_widget_tree", emp_mcp_get_widget_tree}, {"get_selected_widget", emp_mcp_get_selected_widget},
    {"describe_widget", emp_mcp_describe_widget}, {"get_theme", emp_mcp_get_theme},
    {"get_screenshot", emp_mcp_get_screenshot},   {"set_style", emp_mcp_set_style},
    {"create_widget", emp_mcp_create_widget},     {"remove_preview", emp_mcp_remove_preview},
};

/* --- Arguments --- */

bool emp_mcp_fail(emp_mcp_call_t *call, const char *format, ...)
{
    if (call->answer->error[0] == '\0') {
        va_list arguments;
        va_start(arguments, format);
        (void)vsnprintf(call->answer->error, sizeof(call->answer->error), format, arguments);
        va_end(arguments);
    }
    return false;
}

/* Reads the next key of the object and its value. Returns false at the end of the object. The reader must be behind "{". */
static bool next_member(emp_json_t *json, char name[NAME_SIZE])
{
    if (!emp_json_next(json) || json->kind != EMP_JSON_KEY) {
        return false;
    }
    if (!emp_json_copy_text(json, json->start, name, NAME_SIZE)) {
        name[0] = '\0'; /* The name is too long, thus no tool has it. */
    }
    return emp_json_next(json);
}

bool emp_mcp_find(emp_mcp_call_t *call, const char *name, emp_json_t *value)
{
    emp_json_t json = emp_json_open(call->arguments, call->length, 0, &call->failure);
    if (!emp_json_next(&json)) {
        return false;
    }
    char found[NAME_SIZE];
    while (next_member(&json, found)) {
        if (strcmp(found, name) == 0) {
            *value = json;
            return true;
        }
        if (!emp_json_finish(&json)) {
            return false;
        }
    }
    return false;
}

lv_obj_t *emp_mcp_read_widget(emp_mcp_call_t *call, const char *name)
{
    emp_json_t value;
    if (!emp_mcp_find(call, name, &value)) {
        return NULL;
    }
    const bool is_possible = value.number >= 1.0 && value.number <= (double)UINT32_MAX;
    lv_obj_t *widget = is_possible ? emp_mcp_widget_of((uint32_t)value.number) : NULL;
    if (widget == NULL) {
        (void)emp_mcp_fail(call, "The widget %.0f does not exist. Call get_widget_tree again.", value.number);
    }
    return widget;
}

bool emp_mcp_read_text(emp_mcp_call_t *call, const char *name, char *text, size_t size)
{
    emp_json_t value;
    text[0] = '\0';
    if (emp_mcp_find(call, name, &value) && !emp_json_copy_text(&value, value.start, text, size)) {
        return emp_mcp_fail(call, "The argument \"%s\" is longer than %u bytes.", name, (unsigned int)size - 1U);
    }
    return true;
}

double emp_mcp_read_number(emp_mcp_call_t *call, const char *name, double other)
{
    emp_json_t value;
    return emp_mcp_find(call, name, &value) ? value.number : other;
}

bool emp_mcp_read_bool(emp_mcp_call_t *call, const char *name)
{
    emp_json_t value;
    return emp_mcp_find(call, name, &value) && value.is_true;
}

/* --- Check --- */

static bool has_type(emp_json_kind_t kind, emp_mcp_type_t type)
{
    static const emp_json_kind_t kinds[] = {
        [EMP_MCP_WIDGET] = EMP_JSON_NUMBER, [EMP_MCP_TEXT] = EMP_JSON_STRING, [EMP_MCP_NUMBER] = EMP_JSON_NUMBER,
        [EMP_MCP_BOOL] = EMP_JSON_BOOL,     [EMP_MCP_TEXTS] = EMP_JSON_ARRAY, [EMP_MCP_STYLE] = EMP_JSON_OBJECT,
    };
    return kinds[type] == kind;
}

static const emp_mcp_argument_t *find_argument(const emp_mcp_tool_t *tool, const char *name)
{
    for (size_t i = 0; i < EMP_MCP_ARGUMENTS_MAX && tool->arguments[i].name != NULL; i++) {
        if (strcmp(tool->arguments[i].name, name) == 0) {
            return &tool->arguments[i];
        }
    }
    return NULL;
}

/* Reads all arguments one time, thus the functions above find only correct JSON. */
static bool check_arguments(emp_mcp_call_t *call, const emp_mcp_tool_t *tool)
{
    static const char *const type_names[] = {
        [EMP_MCP_WIDGET] = "the number of a widget", [EMP_MCP_TEXT] = "a text",
        [EMP_MCP_NUMBER] = "a number",               [EMP_MCP_BOOL] = "true or false",
        [EMP_MCP_TEXTS] = "a list of texts",         [EMP_MCP_STYLE] = "an object with style fields",
    };
    emp_json_t json = emp_json_open(call->arguments, call->length, 0, &call->failure);
    if (!emp_json_next(&json) || json.kind != EMP_JSON_OBJECT) {
        return emp_mcp_fail(call, "The arguments are not a JSON object.");
    }
    char name[NAME_SIZE];
    while (next_member(&json, name)) {
        const emp_mcp_argument_t *argument = find_argument(tool, name);
        if (argument == NULL) {
            return emp_mcp_fail(call, "The tool %s has no argument \"%s\".", tool->name, name);
        }
        if (!has_type(json.kind, argument->type)) {
            return emp_mcp_fail(call, "The argument \"%s\" must be %s.", name, type_names[argument->type]);
        }
        if (!emp_json_finish(&json)) {
            break;
        }
    }
    if (call->failure.result != EMP_OK || json.kind != EMP_JSON_OBJECT_END || !emp_json_next(&json)) {
        return emp_mcp_fail(call, "The arguments are not correct JSON: %s", call->failure.message);
    }
    for (size_t i = 0; i < EMP_MCP_ARGUMENTS_MAX && tool->arguments[i].name != NULL; i++) {
        emp_json_t value;
        if (tool->arguments[i].is_required && !emp_mcp_find(call, tool->arguments[i].name, &value)) {
            return emp_mcp_fail(call, "The argument \"%s\" is missing.", tool->arguments[i].name);
        }
    }
    return true;
}

static const emp_mcp_tool_t *find_tool(const char *name)
{
    const emp_mcp_tool_t *tool = emp_mcp_tool_at(0);
    for (size_t i = 1; tool != NULL && strcmp(tool->name, name) != 0; i++) {
        tool = emp_mcp_tool_at(i);
    }
    return tool;
}

/* --- Run --- */

void emp_mcp_run(const char *tool, const char *arguments, size_t length, emp_mcp_answer_t *answer)
{
    *answer = (emp_mcp_answer_t){.json = emp_json_writer_open(ANSWER_MAX)};
    emp_mcp_call_t call = {.arguments = arguments, .length = length, .answer = answer};
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        (void)emp_mcp_fail(&call, "%s", emp_result_text(result));
        return;
    }
    const emp_mcp_tool_t *found = find_tool(tool);
    if (found == NULL) {
        (void)emp_mcp_fail(&call, "The app has no tool \"%s\".", tool);
        return;
    }
    if (!check_arguments(&call, found)) {
        return;
    }
    for (size_t i = 0; i < sizeof(handlers) / sizeof(handlers[0]); i++) {
        if (strcmp(handlers[i].name, tool) == 0) {
            handlers[i].run(&call);
        }
    }
    if (emp_json_writer_result(&answer->json) == EMP_ERROR_LIMIT_REACHED) {
        (void)emp_mcp_fail(&call, "The result is too long. Ask for a smaller part.");
    } else if (emp_json_writer_result(&answer->json) != EMP_OK) {
        (void)emp_mcp_fail(&call, "There is no memory for the result.");
    }
}

void emp_mcp_answer_release(emp_mcp_answer_t *answer)
{
    emp_free(answer->json.text);
    emp_free(answer->png);
    *answer = (emp_mcp_answer_t){.error = ""};
}
