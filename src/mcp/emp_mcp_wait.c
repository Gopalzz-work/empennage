/* The tool that waits until the app shows a result. It never blocks: each call looks one time, and the server calls it again. */

#include "mcp_private.h"
#include "message_private.h"

#include <emp_internal/style.h>

#include <string.h>

enum { VALUE_SIZE = 1024 };

typedef enum condition {
    UNTIL_EXISTS,
    UNTIL_GONE,
    UNTIL_VALUE,
    UNTIL_NO_TRANSITION,
    CONDITION_COUNT
} condition_t;

static const char *const condition_names[CONDITION_COUNT] = {
    [UNTIL_EXISTS] = "exists",
    [UNTIL_GONE] = "gone",
    [UNTIL_VALUE] = "value",
    [UNTIL_NO_TRANSITION] = "no_transition",
};

typedef struct wait {
    condition_t condition;
    emp_mcp_search_t search;
    char value[VALUE_SIZE];
    double milliseconds;
} wait_t;

/* --- Arguments --- */

static bool has_argument(emp_mcp_call_t *call, const char *name)
{
    emp_json_t value;
    return emp_mcp_find(call, name, &value);
}

static bool read_condition(emp_mcp_call_t *call, condition_t *condition)
{
    char name[32];
    if (!emp_mcp_read_text(call, "until", name, sizeof(name))) {
        return false;
    }
    for (size_t i = 0; i < CONDITION_COUNT; i++) {
        if (strcmp(condition_names[i], name) == 0) {
            *condition = (condition_t)i;
            return true;
        }
    }
    return emp_mcp_fail(call, "There is no condition \"%s\". The conditions are: exists, gone, value, no_transition.", name);
}

static bool read_wait(emp_mcp_call_t *call, wait_t *wait)
{
    if (!read_condition(call, &wait->condition) || !emp_mcp_read_search(call, &wait->search) ||
        !emp_mcp_read_text(call, "value", wait->value, sizeof(wait->value))) {
        return false;
    }
    const bool has_widget = wait->search.role != EMP_ROLE_NONE || wait->search.has_name;
    if (wait->condition == UNTIL_NO_TRANSITION && has_widget) {
        return emp_mcp_fail(call, "The condition no_transition is for the full app. Remove \"role\" and \"name\".");
    }
    if (wait->condition != UNTIL_NO_TRANSITION && !has_widget) {
        return emp_mcp_fail(call, "Set \"role\", \"name\" or both to select the widget.");
    }
    if (has_argument(call, "value") != (wait->condition == UNTIL_VALUE)) {
        return emp_mcp_fail(call, "The condition value needs the argument \"value\", and no other condition accepts it.");
    }
    wait->milliseconds = emp_mcp_read_number(call, "milliseconds", EMP_MCP_WAIT_TIME_MAX);
    if (wait->milliseconds < 0.0 || wait->milliseconds > (double)EMP_MCP_WAIT_TIME_MAX) {
        return emp_mcp_fail(call, "\"milliseconds\" must be from 0 to %d.", (int)EMP_MCP_WAIT_TIME_MAX);
    }
    return true;
}

/* --- Conditions --- */

/* Compares as numbers with the 9 digits that the agent sees, thus "1.0" is equal to 1. */
static bool is_number(const char *text, double number)
{
    emp_json_failure_t failure = {.result = EMP_OK};
    const size_t length = strlen(text);
    emp_json_t json = emp_json_open(text, length, 0, &failure);
    return emp_json_next(&json) && json.kind == EMP_JSON_NUMBER && json.at == length && (float)json.number == (float)number;
}

static bool has_value(const lv_obj_t *widget, const char *text)
{
    const emp_mcp_value_t value = emp_mcp_value_of(widget);
    switch (value.kind) {
    case EMP_MCP_VALUE_BOOL:
        return strcmp(text, value.is_on ? "true" : "false") == 0;
    case EMP_MCP_VALUE_NUMBER:
        return is_number(text, value.number);
    case EMP_MCP_VALUE_TEXT:
        return strcmp(text, value.text) == 0;
    case EMP_MCP_VALUE_ITEM:
        return value.selected != EMP_NO_INDEX && strcmp(text, value.text) == 0;
    case EMP_MCP_VALUE_TABLE:
        return is_number(text, value.row_count);
    case EMP_MCP_VALUE_NONE:
    default:
        return lv_obj_check_type(widget, &lv_label_class) && strcmp(text, lv_label_get_text(widget)) == 0;
    }
}

/* Returns the first visible widget that fits, or NULL. value can be NULL: each value fits. */
static lv_obj_t *find_visible(const emp_mcp_search_t *search, const char *value)
{
    lv_obj_t *widget = emp_mcp_find_widget(search, NULL, NULL);
    while (widget != NULL && (emp_mcp_is_hidden(widget) || (value != NULL && !has_value(widget, value)))) {
        widget = emp_mcp_find_widget(search, NULL, widget);
    }
    return widget;
}

/* --- The answer --- */

static void write_widget(emp_mcp_call_t *call, lv_obj_t *widget)
{
    emp_json_writer_t *json = &call->answer->json;
    const uint32_t number = emp_mcp_number_of(widget);
    if (number == 0U) {
        (void)emp_mcp_fail(call, "There is no memory for the number of the widget.");
        return;
    }
    const emp_mcp_value_t value = emp_mcp_value_of(widget);
    emp_json_write_key(json, "widget");
    emp_json_write_number(json, number);
    emp_mcp_write_value(json, &value);
    if (lv_obj_check_type(widget, &lv_label_class)) {
        emp_json_write_key(json, "text");
        emp_json_write_text(json, lv_label_get_text(widget));
    }
}

/* widget can be NULL. */
static void write_result(emp_mcp_call_t *call, const wait_t *wait, bool is_true, uint32_t time, lv_obj_t *widget)
{
    emp_json_writer_t *json = &call->answer->json;
    emp_json_write_object(json);
    emp_json_write_key(json, "condition");
    emp_json_write_text(json, condition_names[wait->condition]);
    emp_json_write_key(json, "result");
    emp_json_write_text(json, is_true ? "condition_true" : "time_over");
    emp_json_write_key(json, "milliseconds");
    emp_json_write_number(json, time);
    if (widget != NULL) {
        write_widget(call, widget);
    }
    emp_json_write_object_end(json);
}

void emp_mcp_wait_for(emp_mcp_call_t *call)
{
    wait_t wait;
    if (!read_wait(call, &wait)) {
        return;
    }
    lv_obj_t *widget = NULL;
    bool is_true = false;
    if (wait.condition == UNTIL_NO_TRANSITION) {
        is_true = !emp_style_has_transition();
    } else {
        widget = find_visible(&wait.search, wait.condition == UNTIL_VALUE ? wait.value : NULL);
        is_true = (widget != NULL) == (wait.condition != UNTIL_GONE);
    }
    const uint32_t time = lv_tick_elaps(call->answer->start);
    if (!is_true && !call->answer->must_end && (double)time < wait.milliseconds) {
        call->answer->is_waiting = true;
        return;
    }
    if (!is_true && wait.condition == UNTIL_VALUE) { /* The agent sees the value that the widget has instead. */
        widget = find_visible(&wait.search, NULL);
    }
    write_result(call, &wait, is_true, time, widget);
}
