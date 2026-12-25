/* The agent sees the selection and the values of the inspector. */

#include "agent.h"
#include "inspector_view.h"

#include <emp_internal/style.h>
#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdio.h>

static const emp_style_t card = {
    .name = "card", .pad = 4, .w = 50, .h = 40, .bg = EMP_BLUE_500, .hover = {.bg = EMP_BLUE_600},
};

static void check_selection(lv_obj_t *screen, lv_obj_t *box)
{
    emp_check(!agent_call("get_selected_widget", "{}") && agent_has_error("press F12"),
              "without a selection, the error tells what to do");
    emp_check(emp_inspector_start(0) == EMP_OK && emp_test_key(EMP_KEY_F12, 0) == EMP_OK && emp_test_click(box) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && view_is_open(screen),
              "the developer selects the box");
    const uint32_t number = agent_find("'styles':['card']");
    emp_check(agent_call("get_selected_widget", "{}") && agent_widget() == number, "the agent gets the selected widget");
    emp_check(view_has_line(screen, NULL, "pad_t", "4 steps, 16 px", "card, base") &&
                  agent_has("['pad_t','4 steps, 16 px','card, base']"),
              "the agent and the developer see the same length");
    emp_check(view_has_line(screen, NULL, "w", "50 steps, 200 px", "card, base") &&
                  agent_has("['w','50 steps, 200 px','card, base']"),
              "the agent and the developer see the same width");
    emp_check(agent_has("lv_obj, 200 x 160 px at 0, 0"), "the summary has the box");
    emp_check(agent_find("'type'") != 0U && !agent_call("describe_widget", "{'widget':9999}") &&
                  agent_has_error("does not exist"),
              "a widget that does not exist is an error");
    emp_check(emp_test_key(EMP_KEY_F12, 0) == EMP_OK && !agent_call("get_selected_widget", "{}") &&
                  agent_has_error("No widget is selected"),
              "a closed inspector has no selection");
}

static void check_local_style(lv_obj_t *box)
{
    /* The hover state of a style is stronger than a local LVGL style without a state. */
    emp_check(emp_test_mouse_move(700, 500) == EMP_OK, "the mouse leaves the box");
    lv_obj_set_width(box, 77);
    const uint32_t number = agent_find("'styles':['card']");
    emp_check(agent_call("describe_widget", "{'widget':%u}", (unsigned int)number) &&
                  agent_has("['w','77 px','local LVGL style']"),
              "the description has the source that is stronger than the style, without a new frame");
}

/* The answer has each fact of the style module, for a widget of each component. */
static void check_component(lv_obj_t *widget, const char *component)
{
    static emp_style_fact_t facts[96];
    size_t count = 0;
    char key[64];
    (void)snprintf(key, sizeof(key), "'component':'%s'", component);
    const unsigned int number = agent_find(key);
    emp_check(widget != NULL && number != 0U && agent_call("describe_widget", "{'widget':%u}", number), component);
    emp_check(widget != NULL && emp_style_describe(widget, LV_PART_MAIN, facts, sizeof(facts) / sizeof(facts[0]), &count) ==
                  EMP_OK && count > 0U,
              "the widget has final values");
    for (size_t i = 0; i < count; i++) {
        char line[192];
        (void)snprintf(line, sizeof(line), "['%s','%s','", facts[i].field, facts[i].value);
        emp_check(agent_has(line), "the answer has the value of the style module");
    }
    lv_obj_delete(widget);
}

static void write_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    (void)table;
    (void)row;
    (void)column;
    (void)user_data;
    (void)snprintf(text, size, "Cell");
}

static void check_components(lv_obj_t *screen)
{
    static const char *const items[] = {"One", "Two"};
    static const emp_tab_t tabs[] = {{.text = "One"}};
    static const emp_table_column_t columns[] = {{.title = "One"}};
    check_component(emp_label_create(screen, &(emp_label_desc_t){.text = "A"}), "label");
    check_component(emp_button_create(screen, &(emp_button_desc_t){.text = "A"}), "button");
    check_component(emp_checkbox_create(screen, &(emp_checkbox_desc_t){.text = "A"}), "checkbox");
    check_component(emp_switch_create(screen, &(emp_switch_desc_t){.text = "A"}), "switch");
    check_component(emp_slider_create(screen, &(emp_slider_desc_t){.accessible_name = "A"}), "slider");
    check_component(emp_select_create(screen, &(emp_select_desc_t){.items = items, .item_count = 2, .accessible_name = "A"}),
                    "select");
    check_component(emp_tabs_create(screen, &(emp_tabs_desc_t){.tabs = tabs, .tab_count = 1, .accessible_name = "A"}),
                    "tabs");
    check_component(emp_text_input_create(screen, &(emp_text_input_desc_t){.placeholder = "A"}), "text_input");
    check_component(emp_table_create(screen, &(emp_table_desc_t){.columns = columns, .column_count = 1,
                                                                 .get_cell = write_cell, .accessible_name = "A"}),
                    "table");
    check_component(emp_dialog_create(screen, &(emp_dialog_desc_t){.title = "A"}), "dialog");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    lv_obj_t *screen = emp_test_screen();
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &card) == EMP_OK, "the box has a style");
    check_selection(screen, box);
    check_local_style(box);
    check_components(screen);
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
