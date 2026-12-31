/* The parts of the MCP server that its sources share. */

#ifndef EMP_MCP_PRIVATE_H
#define EMP_MCP_PRIVATE_H

#include "tools_private.h"

#include <emp_internal/json.h>
#include <emp_internal/log.h>
#include <emp_internal/mcp_call.h>
#include <empennage/component.h>
#include <empennage/style.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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

/* --- emp_mcp_value.c: the values of components --- */

typedef enum emp_mcp_value_kind {
    EMP_MCP_VALUE_NONE, /* The widget is not a component, or the component has no value, for example a button. */
    EMP_MCP_VALUE_BOOL,   /* a checkbox or a switch: is_on */
    EMP_MCP_VALUE_NUMBER, /* a slider: number */
    EMP_MCP_VALUE_TEXT,   /* a text input: text, is_read_only and has_error */
    EMP_MCP_VALUE_ITEM,   /* a select or tabs: selected is the index of the item, and text is its text */
    EMP_MCP_VALUE_TABLE   /* a table: selected is the row, and row_count */
} emp_mcp_value_kind_t;

typedef struct emp_mcp_value {
    emp_mcp_value_kind_t kind;
    bool is_on;
    bool is_read_only;
    bool has_error;
    double number;
    const char *text; /* not a copy: it is valid until the component changes */
    uint32_t selected; /* EMP_NO_INDEX: none */
    uint32_t row_count;
} emp_mcp_value_t;

/* Returns the value that a component has now. The fields that the kind does not name are 0. */
emp_mcp_value_t emp_mcp_value_of(const lv_obj_t *widget);

/* Writes the keys of the value into the open object. A value of the kind EMP_MCP_VALUE_NONE writes nothing. */
void emp_mcp_write_value(emp_json_writer_t *json, const emp_mcp_value_t *value);

/* --- emp_mcp_search.c: the search by role and name --- */

enum { EMP_MCP_NAME_SIZE = 512 }; /* for the name of a search */

/* {0} fits each component and each text, but not the inner parts of a component. */
typedef struct emp_mcp_search {
    bool has_all;    /* also the inner parts and the widgets without a role */
    emp_role_t role; /* EMP_ROLE_NONE: each role */
    bool has_name;
    char name[EMP_MCP_NAME_SIZE]; /* It must be equal to the full name. */
} emp_mcp_search_t;

/* Reads the arguments "role" and "name". Both can be missing. Returns false after an error. */
bool emp_mcp_read_search(emp_mcp_call_t *call, emp_mcp_search_t *search);

/* Returns the first widget that fits and comes behind the widget "after", or NULL. If after is NULL, the search starts at root.
 * If root is NULL, it goes through all windows with their dialogs and open lists. A hidden widget also fits. The function calls
 * no callback of the app and does not calculate the layout. */
lv_obj_t *emp_mcp_find_widget(const emp_mcp_search_t *search, lv_obj_t *root, lv_obj_t *after);

/* As the functions of component.h, but a label of LVGL with a text has the role EMP_ROLE_TEXT, and its text is its name. */
emp_role_t emp_mcp_role_of(const lv_obj_t *widget);
const char *emp_mcp_name_of(const lv_obj_t *widget);

/* Returns true if the widget or a widget around it is hidden. */
bool emp_mcp_is_hidden(const lv_obj_t *widget);

/* The name of a role for the agent. NULL for EMP_ROLE_NONE. */
const char *emp_mcp_role_name(emp_role_t role);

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

/* --- emp_mcp_log.c: the last messages of the log --- */

/* Starts to keep the messages of the log. Returns false if there is no memory, or if the log accepts no more functions. */
bool emp_mcp_log_start(void);

/* Releases the messages. It has no effect if the app keeps none. */
void emp_mcp_log_stop(void);

/* --- emp_mcp_server.c --- */

/* Returns true if the server runs and the app allows an agent to click and type. */
bool emp_mcp_allows_input(void);

/* --- The tools. Each function writes the answer or an error, or it sets is_waiting of the answer and writes nothing. --- */

void emp_mcp_get_widget_tree(emp_mcp_call_t *call);
void emp_mcp_get_theme(emp_mcp_call_t *call);
void emp_mcp_get_selected_widget(emp_mcp_call_t *call);
void emp_mcp_describe_widget(emp_mcp_call_t *call);
void emp_mcp_get_screenshot(emp_mcp_call_t *call);
void emp_mcp_set_style(emp_mcp_call_t *call);
void emp_mcp_create_widget(emp_mcp_call_t *call);
void emp_mcp_remove_preview(emp_mcp_call_t *call);
void emp_mcp_wait_for(emp_mcp_call_t *call);
void emp_mcp_get_log(emp_mcp_call_t *call);
void emp_mcp_click(emp_mcp_call_t *call);
void emp_mcp_press_key(emp_mcp_call_t *call);
void emp_mcp_type_text(emp_mcp_call_t *call);
void emp_mcp_scroll(emp_mcp_call_t *call);

/* Calculates the layout and then writes the styles and the final values of the widget. A callback of the app for the new
 * layout can delete the widget. The call then has an error. */
void emp_mcp_write_description(emp_mcp_call_t *call, uint32_t number);

#endif
