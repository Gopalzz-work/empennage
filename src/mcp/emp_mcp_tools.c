/* The tools as the agent sees them. The descriptions are instructions for the agent. */

#include "tools_private.h"

#include <string.h>

#define STYLE_FORMAT \
    "The fields have the names and the units of emp_style_t in C. Example: {\"pad\": 4, \"bg\": \"EMP_PRIMARY\", " \
    "\"bg.opacity\": 90, \"w\": \"EMP_FULL\", \"col_tracks\": [\"EMP_FR(1)\", 40], \"hover\": {\"bg\": " \
    "\"EMP_ACCENT\"}}. The blocks are sm, md, lg, hover, focus, pressed and disabled."

static const emp_mcp_tool_t tools[] = {
    {"get_widget_tree",
     "Lists the components and the texts of all windows, one line for each: the number, the role, the name, the value and the "
     "states, for example: 12 checkbox \"News\" {\"value\":true} disabled. The value is true or false for a checkbox or a switch, the number of a slider, "
     "the content of a text_input, or the index of the selected item of a select or tabs, with its text in \"item\". A table "
     "has \"rows\" and \"selected_row\". The first index is 0, and null is no selection. Other tools need the number of a "
     "widget.",
     true,
     {{"widget", EMP_MCP_WIDGET, false, "Lists only this widget and the widgets in it."},
      {"role", EMP_MCP_TEXT, false,
       "Lists only this role: label, button, text_input, checkbox, switch, slider, select, tabs, dialog or table."},
      {"name", EMP_MCP_TEXT, false, "Lists only the widgets with exactly this name."},
      {"all", EMP_MCP_BOOL, false,
       "Lists all widgets as JSON, also containers and the inner parts of components, with the parent, the type, the box in "
       "logical pixels and the names of the styles."}}},
    {"get_selected_widget",
     "Returns the widget that the developer selected in the app. The developer presses F12 and clicks a widget. Use this "
     "tool if the developer writes about \"this\" widget.",
     true,
     {{0}}},
    {"describe_widget",
     "Returns the box, the styles and each final value of a widget, and the style and the block that supplied each value. "
     "Use this tool to find why a widget has its size, its position or its color.",
     true,
     {{"widget", EMP_MCP_WIDGET, true, "The number of the widget."}}},
    {"get_theme", "Returns the design tokens of the active theme with their values. Lengths are logical pixels.", true, {{0}}},
    {"get_screenshot",
     "Returns an image of one window. The panel of the inspector is not on it. Use this tool after each change to see the "
     "result.",
     true,
     {{"widget", EMP_MCP_WIDGET, false, "A widget in the window. Without it, the result is the first window."}}},
    {"set_style",
     "Changes the look or the layout of a widget as a preview. The source code does not change. A second call for the same "
     "widget replaces the first one. The result has the new final values. If a value did not change, a stronger style "
     "supplied it.",
     false,
     {{"widget", EMP_MCP_WIDGET, true, "The number of the widget."}, {"style", EMP_MCP_STYLE, true, STYLE_FORMAT}}},
    {"create_widget",
     "Makes a new widget as a preview. The source code does not change, and the widget does nothing if the user clicks it. "
     "Returns the number of the widget. The panels of tabs are widgets in the tabs: get_widget_tree lists them with \"all\".",
     false,
     {{"type", EMP_MCP_TEXT, true,
       "container, label, button, checkbox, switch, slider, select, tabs, text_input or table. In C, a container is "
       "emp_box_create."},
      {"parent", EMP_MCP_WIDGET, true, "The number of the parent."},
      {"index", EMP_MCP_NUMBER, false, "The place among the children of the parent. 0 is the first one. Default: the last one."},
      {"text", EMP_MCP_TEXT, false, "The text of the widget. For a text_input, its content."},
      {"variant", EMP_MCP_TEXT, false,
       "The C name of the variant of a label, a button or tabs, for example EMP_BUTTON_OUTLINE or EMP_LABEL_TITLE."},
      {"size", EMP_MCP_TEXT, false, "EMP_SIZE_SM, EMP_SIZE_MD or EMP_SIZE_LG."},
      {"items", EMP_MCP_TEXTS, false,
       "The items of a select, the titles of tabs, or the titles of the columns of a table."},
      {"placeholder", EMP_MCP_TEXT, false, "The text of an empty text_input or select."},
      {"value", EMP_MCP_NUMBER, false,
       "The value of a slider from 0 to 100, the selected item of a select or tabs, or the number of rows of a table."},
      {"checked", EMP_MCP_BOOL, false, "The value of a checkbox or a switch."},
      {"disabled", EMP_MCP_BOOL, false, "The user cannot use the widget."},
      {"style", EMP_MCP_STYLE, false, STYLE_FORMAT}}},
    {"remove_preview",
     "Removes the changes of set_style and create_widget. Call it before the developer starts to use the app again.",
     false,
     {{"widget", EMP_MCP_WIDGET, false, "Removes only the changes of this widget. Without it, removes all changes."}}},
    {"wait_for",
     "Waits until the app shows a result, for example after it loads data, or before get_screenshot. \"result\" is condition_true, "
     "or time_over if the condition was not true in time. \"milliseconds\" is the time of the wait. A hidden widget does not "
     "exist for this tool.",
     true,
     {{"until", EMP_MCP_TEXT, true,
       "exists: a widget with the role and the name is visible. gone: no such widget is visible. value: such a widget has the "
       "value. no_transition: no transition of a style runs in the app."},
      {"role", EMP_MCP_TEXT, false,
       "The role of the widget as in get_widget_tree. Each condition except no_transition needs a role, a name or both."},
      {"name", EMP_MCP_TEXT, false, "The full name of the widget as in get_widget_tree."},
      {"value", EMP_MCP_TEXT, false,
       "Only for the condition value, always as a text: \"true\" or \"false\" for a checkbox or a switch, the number of a slider, "
       "the content of a text_input, the text of the selected item of a select or tabs, the number of rows of a table, or the "
       "text of a label."},
      {"milliseconds", EMP_MCP_NUMBER, false, "The longest time of the wait, from 0 to 8000. Default: 8000."}}},
    {"get_log",
     "Returns messages of Empennage, the oldest first, each with its number, its level and its text. A wrong call of the app "
     "writes its reason here. Call this tool after a change of the code, or if a widget is missing or looks wrong. The output of "
     "the app itself is not here. The app keeps the last 200 messages: \"lost\" is the number of messages that are not there any "
     "more. For the next call, use \"last\" as \"after\", then the result has only new messages. The numbers start again with the "
     "app, thus call the tool without \"after\" after a restart.",
     true,
     {{"after", EMP_MCP_NUMBER, false, "Returns only the messages after this number. Without it, returns all messages."},
      {"level", EMP_MCP_TEXT, false,
       "error returns only errors. warning returns errors and warnings. Without it, the result has all levels."}}},
};

#define INPUT_NOTE \
    " It is a real action of the app, for example a delete. It works only if the developer allows input. The result has the " \
    "value of the widget after the action. Use get_widget_tree to see other changes."

static const emp_mcp_tool_t input_tools[] = {
    {"click",
     "Clicks the center of a widget, as a user does. If the widget is outside of the visible part of a list or a page, it "
     "scrolls into view first. To move a slider, use press_key." INPUT_NOTE,
     false,
     {{"widget", EMP_MCP_WIDGET, true, "The number of the widget."}}},
    {"press_key",
     "Gives the focus to a widget, then presses and releases a key. In a dialog, the focus does not move: Enter selects the "
     "default button, and Escape closes the dialog if this is possible. For letters and digits, use type_text." INPUT_NOTE,
     false,
     {{"widget", EMP_MCP_WIDGET, true, "The number of the widget that gets the key."},
      {"key", EMP_MCP_TEXT, true,
       "Enter, Escape, Tab, Space, Backspace, Delete, Up, Down, Left, Right, Home, End, PageUp, PageDown, or F1 to F12. With "
       "control, also A, which selects the full text of a text_input."},
      {"shift", EMP_MCP_BOOL, false, "Holds Shift during the key."},
      {"control", EMP_MCP_BOOL, false, "Holds Ctrl during the key."},
      {"alt", EMP_MCP_BOOL, false, "Holds Alt during the key."}}},
    {"type_text",
     "Gives the focus to a widget, then types a text at the cursor. To replace the content of a text_input, first use press_key "
     "with the key A and control." INPUT_NOTE,
     false,
     {{"widget", EMP_MCP_WIDGET, true, "The number of the widget that gets the text."},
      {"text", EMP_MCP_TEXT, true, "The text, with 4095 bytes or less. Line ends have no effect: use press_key with Enter."}}},
    {"scroll",
     "Turns the mouse wheel above the center of a widget. The result has the distance in logical pixels. The distance 0 means "
     "that the content is at its end or does not scroll." INPUT_NOTE,
     false,
     {{"widget", EMP_MCP_WIDGET, true, "The number of the widget."},
      {"down", EMP_MCP_NUMBER, false, "Steps of the wheel. One step is 100 logical pixels. A negative number scrolls up."},
      {"right", EMP_MCP_NUMBER, false, "Steps to the right. A negative number scrolls to the left."}}},
};

enum { TOOL_COUNT = sizeof(tools) / sizeof(tools[0]), INPUT_TOOL_COUNT = sizeof(input_tools) / sizeof(input_tools[0]) };

const emp_mcp_tool_t *emp_mcp_tool_at(size_t index)
{
    if (index < TOOL_COUNT) {
        return &tools[index];
    }
    return index - TOOL_COUNT < INPUT_TOOL_COUNT ? &input_tools[index - TOOL_COUNT] : NULL;
}

bool emp_mcp_is_input_tool(const emp_mcp_tool_t *tool)
{
    bool is_input = false;
    for (size_t i = 0; i < INPUT_TOOL_COUNT; i++) {
        is_input = is_input || tool == &input_tools[i];
    }
    return is_input;
}

const emp_mcp_tool_t *emp_mcp_find_tool(const char *name)
{
    const emp_mcp_tool_t *tool = emp_mcp_tool_at(0);
    for (size_t i = 1; tool != NULL && strcmp(tool->name, name) != 0; i++) {
        tool = emp_mcp_tool_at(i);
    }
    return tool;
}
