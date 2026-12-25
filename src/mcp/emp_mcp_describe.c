/* The tools that show what the developer sees in the inspector. */

#include "mcp_private.h"

#include <emp_internal/inspector.h>

#include <string.h>

static emp_inspector_text_t description; /* It is too large for the stack. */

/* Returns the next line of the text, and moves the text behind it. */
static char *take_line(char **text)
{
    char *line = *text;
    char *end = strchr(line, '\n');
    if (end != NULL) {
        *end = '\0';
        *text = end + 1;
    } else {
        *text = line + strlen(line);
    }
    return line;
}

void emp_mcp_write_description(emp_mcp_call_t *call, uint32_t number)
{
    emp_json_writer_t *json = &call->answer->json;
    lv_obj_t *widget = emp_mcp_lay_out(number);
    if (widget == NULL) {
        (void)emp_mcp_fail(call, "The app deleted the widget when its layout changed.");
        return;
    }
    emp_inspector_describe(widget, &description);
    emp_json_write_object(json);
    emp_json_write_key(json, "widget");
    emp_json_write_number(json, number);
    emp_json_write_key(json, "summary");
    emp_json_write_text(json, description.header);
    emp_json_write_key(json, "values");
    emp_json_write_array(json);
    char *names = description.names;
    char *values = description.values;
    char *sources = description.sources;
    while (*names != '\0') {
        const char *name = take_line(&names);
        const char *value = take_line(&values);
        const char *source = take_line(&sources);
        if (name[0] == '\0') {
            continue; /* the empty line before a different part of the widget */
        }
        emp_json_write_array(json);
        emp_json_write_text(json, name);
        emp_json_write_text(json, value);
        emp_json_write_text(json, source);
        emp_json_write_array_end(json);
    }
    emp_json_write_array_end(json);
    emp_json_write_object_end(json);
}

void emp_mcp_describe_widget(emp_mcp_call_t *call)
{
    lv_obj_t *widget = emp_mcp_read_widget(call, "widget");
    if (widget != NULL) {
        emp_mcp_write_description(call, emp_mcp_number_of(widget));
    }
}

void emp_mcp_get_selected_widget(emp_mcp_call_t *call)
{
    lv_obj_t *widget = emp_inspector_selected();
    if (widget == NULL) {
        (void)emp_mcp_fail(call, "No widget is selected. Ask the developer to press F12 in the app and to click the widget.");
        return;
    }
    emp_mcp_write_description(call, emp_mcp_number_of(widget));
}
