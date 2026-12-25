/* The parts of the MCP server that its sources share. */

#ifndef EMP_MCP_PRIVATE_H
#define EMP_MCP_PRIVATE_H

#include <emp_internal/json.h>
#include <emp_internal/log.h>
#include <emp_internal/mcp_call.h>
#include <empennage/style.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- emp_mcp_tools.c: the names and the arguments of all tools. This file knows no LVGL and no widget. --- */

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

/* --- emp_mcp_call.c: the arguments of a call --- */

typedef struct emp_mcp_call {
    const char *arguments;
    size_t length;
    emp_json_failure_t failure;
    emp_mcp_answer_t *answer;
} emp_mcp_call_t;

/* Writes the error of the call. A second error has no effect. Returns false. */
bool emp_mcp_fail(emp_mcp_call_t *call, const char *format, ...) EMP_PRINTF_ARGUMENTS;

/* Finds an argument. Returns false if the call does not have it. value is then not valid. */
bool emp_mcp_find(emp_mcp_call_t *call, const char *name, emp_json_t *value);

/* Reads the widget of an argument. Without the argument, the result is NULL and there is no error. If the widget does not
 * exist, the call has an error. */
lv_obj_t *emp_mcp_read_widget(emp_mcp_call_t *call, const char *name);

/* Writes an empty text if the call does not have the argument. Returns false after an error. */
bool emp_mcp_read_text(emp_mcp_call_t *call, const char *name, char *text, size_t size);
double emp_mcp_read_number(emp_mcp_call_t *call, const char *name, double other);
bool emp_mcp_read_bool(emp_mcp_call_t *call, const char *name);

/* --- emp_mcp_widgets.c: numbers for widgets --- */

/* Returns the number of the widget. The first call gives it a new number. A number is never used again. Returns 0 if there is
 * no memory. */
uint32_t emp_mcp_number_of(lv_obj_t *widget);

/* Returns NULL if the widget does not exist any more, or if no widget got this number. */
lv_obj_t *emp_mcp_widget_of(uint32_t number);

/* Calculates the layout of the widget. Returns NULL if a callback of the app deleted it. */
lv_obj_t *emp_mcp_lay_out(uint32_t number);

/* --- emp_mcp_preview.c: the changes that the agent made --- */

/* A widget with this number does not exist any more. */
void emp_mcp_preview_forget(uint32_t number);

/* Returns true if the agent made the widget or changed its style. */
bool emp_mcp_has_preview(uint32_t number);

/* Stores that the agent made this widget. */
bool emp_mcp_preview_add_widget(emp_mcp_call_t *call, lv_obj_t *widget);

/* Applies the argument "style" as the preview style of the widget. It replaces the preview style before. A call without the
 * argument changes nothing. Returns false after an error, and the widget then does not change. */
bool emp_mcp_preview_apply(emp_mcp_call_t *call, lv_obj_t *widget);

/* --- The tools. Each function writes the answer or an error. --- */

void emp_mcp_get_widget_tree(emp_mcp_call_t *call);
void emp_mcp_get_theme(emp_mcp_call_t *call);
void emp_mcp_get_selected_widget(emp_mcp_call_t *call);
void emp_mcp_describe_widget(emp_mcp_call_t *call);
void emp_mcp_get_screenshot(emp_mcp_call_t *call);
void emp_mcp_set_style(emp_mcp_call_t *call);
void emp_mcp_create_widget(emp_mcp_call_t *call);
void emp_mcp_remove_preview(emp_mcp_call_t *call);

/* Calculates the layout and then writes the styles and the final values of the widget. A callback of the app for the new
 * layout can delete the widget. The call then has an error. */
void emp_mcp_write_description(emp_mcp_call_t *call, uint32_t number);

#endif
