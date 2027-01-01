/* The list of the widgets, the numbers of the widgets, the theme, and wrong arguments. */

#include "agent.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

static const emp_style_t card = {.name = "card", .flow = EMP_COLUMN, .pad = 4, .w = 50, .h = 40};

static lv_obj_t *add_box(lv_obj_t *parent)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    return box;
}

static void check_tree(lv_obj_t *screen)
{
    lv_obj_t *box = add_box(screen);
    emp_check(emp_style_apply(box, &card) == EMP_OK, "the box has a style");
    lv_obj_t *button = emp_button_create(box, &(emp_button_desc_t){.text = "Save \"all\"", .disabled = true});
    const uint32_t box_number = agent_find("'styles':['card']");
    emp_check(box_number != 0U && agent_has("'x':0,'y':0,'width':200,'height':160,'states':[],'styles':['card']}"),
              "the tree has the box and the style");
    const uint32_t button_number = agent_find("'component':'button','name':'Save \\'all\\''");
    emp_check(button_number != 0U && agent_has("'x':16,'y':16,") && agent_has("'states':['disabled']"),
              "the tree has the component, its name, its position and its state");
    emp_check(agent_has("'text':'Save \\'all\\''"), "the tree has the text of a label");
    emp_check(agent_call("get_widget_tree", "{'widget':%u,'all':true}", (unsigned int)button_number) &&
                  agent_widget() == button_number && strstr(agent_answer()->json.text, "card") == NULL,
              "an agent can list a part of the tree, and the numbers stay the same");

    lv_obj_delete(button);
    emp_check(!agent_call("get_widget_tree", "{'widget':%u,'all':true}", (unsigned int)button_number) &&
                  agent_has_error("does not exist"),
              "a deleted widget has no number any more");
    button = emp_button_create(box, &(emp_button_desc_t){.text = "New"});
    emp_check(button != NULL && agent_find("'component':'button'") > button_number, "a new widget has a new number");
    lv_obj_set_hidden(box, true);
    emp_check(agent_find("'hidden':true") == box_number, "the tree shows hidden widgets");
    lv_obj_delete(box);
}

/* Returns a box for components that the user can click: they are below each other. */
static lv_obj_t *add_form(lv_obj_t *screen)
{
    static const emp_style_t form = {.name = "form", .flow = EMP_COLUMN, .gap = 2, .w = EMP_FULL, .h = EMP_FIT};
    lv_obj_t *box = add_box(screen);
    emp_check(emp_style_apply(box, &form) == EMP_OK, "the form has a style");
    return box;
}

static void check_on_off(lv_obj_t *screen)
{
    lv_obj_t *form = add_form(screen);
    lv_obj_t *theme = emp_switch_create(form, &(emp_switch_desc_t){.text = "Dark theme"});
    lv_obj_t *news = emp_checkbox_create(form, &(emp_checkbox_desc_t){.text = "News", .checked = true});
    emp_check(agent_find("'component':'switch','name':'Dark theme','value':false,") != 0U, "a new switch is off");
    emp_check(agent_find("'component':'checkbox','name':'News','value':true,") != 0U, "the checkbox is checked");
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(theme) == EMP_OK && emp_test_click(news) == EMP_OK,
              "the user clicks the switch and the checkbox");
    emp_check(agent_find("'component':'switch','name':'Dark theme','value':true,") != 0U,
              "the tree shows that the switch is on");
    emp_check(agent_find("'component':'checkbox','name':'News','value':false,") != 0U,
              "the tree shows that the checkbox is not checked");
    lv_obj_delete(form);
}

static void check_slider(lv_obj_t *screen)
{
    lv_obj_t *slider = emp_slider_create(screen, &(emp_slider_desc_t){.max = 1.0, .step = 0.1, .accessible_name = "Volume"});
    emp_check(agent_find("'component':'slider','name':'Volume','value':0,") != 0U, "the tree has the number of a slider");
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_key(LV_KEY_RIGHT, 0) == EMP_OK, "the user moves the slider");
    emp_check(agent_find("'component':'slider','name':'Volume','value':0.1,") != 0U, "the tree has the new number");
    lv_obj_delete(slider);
}

static void check_items(lv_obj_t *screen)
{
    static const char *const sizes[] = {"Small", "Large"};
    static const emp_tab_t pages[] = {{.text = "General"}, {.text = "Network"}};
    lv_obj_t *form = add_form(screen);
    lv_obj_t *select = emp_select_create(form, &(emp_select_desc_t){
        .items = sizes, .item_count = 2, .placeholder = "Select a size", .accessible_name = "Size"});
    emp_check(agent_find("'component':'select','name':'Size','value':null,'x'") != 0U, "no item is selected");
    emp_check(emp_select_set_selected(select, 1) == EMP_OK &&
                  agent_find("'component':'select','name':'Size','value':1,'item':'Large',") != 0U,
              "the tree has the selected item of a select");
    lv_obj_t *tabs = emp_tabs_create(form, &(emp_tabs_desc_t){.tabs = pages, .tab_count = 2, .accessible_name = "Pages"});
    emp_check(agent_find("'component':'tabs','name':'Pages','value':0,'item':'General',") != 0U,
              "the tree has the selected item of tabs");
    emp_check(emp_tabs_set_selected(tabs, 1) == EMP_OK &&
                  agent_find("'component':'tabs','name':'Pages','value':1,'item':'Network',") != 0U,
              "the tree has the new item of tabs");
    lv_obj_clean(tabs);
    emp_check(agent_find("'component':'tabs','name':'Pages','value':1,'item':'',") != 0U,
              "the app deleted the tabs, thus the item has no text");
    emp_check(emp_tabs_create(form, &(emp_tabs_desc_t){.accessible_name = "Empty"}) != NULL &&
                  agent_find("'component':'tabs','name':'Empty','value':null,'x'") != 0U,
              "a component without tabs has no selected item");
    lv_obj_delete(form);
}

static void check_text_input(lv_obj_t *screen)
{
    lv_obj_t *form = add_form(screen);
    lv_obj_t *input = emp_text_input_create(form, &(emp_text_input_desc_t){.text = "Ada", .accessible_name = "Name"});
    emp_check(agent_find("'component':'text_input','name':'Name','value':'Ada',") != 0U && agent_has("'states':[],"),
              "the tree has the content of a text input");
    emp_check(emp_text_input_set_text(input, "") == EMP_OK && emp_text_input_set_error(input, true) == EMP_OK &&
                  agent_find("'component':'text_input','name':'Name','value':'',") != 0U && agent_has("'states':['error']"),
              "an empty text input has an empty value, and the error is a state");
    lv_obj_t *key = emp_text_input_create(form, &(emp_text_input_desc_t){
        .text = "42", .accessible_name = "Key", .read_only = true, .disabled = true});
    emp_check(key != NULL && agent_find("'component':'text_input','name':'Key','value':'42',") != 0U &&
                  agent_has("'states':['disabled','read_only']"),
              "read-only is a state");
    lv_obj_delete(form);
}

static void get_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    (void)table;
    (void)column;
    (void)user_data;
    (void)snprintf(text, size, "%u", (unsigned int)row);
}

static void check_table(lv_obj_t *screen)
{
    static const emp_table_column_t column = {.title = "Number"};
    lv_obj_t *table = emp_table_create(screen, &(emp_table_desc_t){
        .columns = &column, .column_count = 1, .row_count = 5000, .get_cell = get_cell, .accessible_name = "Numbers"});
    emp_check(agent_find("'component':'table','name':'Numbers','rows':5000,'selected_row':null,") != 0U,
              "the tree has the number of rows, and no row is selected");
    emp_check(emp_table_set_selected(table, 7) == EMP_OK &&
                  agent_find("'component':'table','name':'Numbers','rows':5000,'selected_row':7,") != 0U,
              "the tree has the selected row");
    emp_check(emp_table_update(table, 3) == EMP_OK &&
                  agent_find("'component':'table','name':'Numbers','rows':3,'selected_row':null,") != 0U,
              "the tree has the new number of rows");
    lv_obj_delete(table);
}

/* The role of a widget belongs to the app. The value comes from the component. */
static void check_other_roles(lv_obj_t *screen)
{
    lv_obj_t *box = add_box(screen);
    lv_obj_t *button = emp_button_create(box, &(emp_button_desc_t){.text = "Save"});
    emp_check(button != NULL && agent_find("'component':'button','name':'Save','x'") != 0U, "a button has no value");
    emp_check(emp_accessibility_set(box, EMP_ROLE_SLIDER, "Own") == EMP_OK &&
                  agent_find("'component':'slider','name':'Own','x'") != 0U,
              "a widget of the app with a role has no value");
    lv_obj_t *key = emp_switch_create(box, &(emp_switch_desc_t){.text = "Mute", .on = true});
    emp_check(emp_accessibility_set(key, EMP_ROLE_BUTTON, "Mute") == EMP_OK &&
                  agent_find("'component':'button','name':'Mute','value':true,") != 0U,
              "a switch with a different role keeps its value");
    lv_obj_delete(box);
}

static void check_long_tree(lv_obj_t *screen)
{
    lv_obj_t *box = add_box(screen);
    for (int i = 0; i < 600; i++) {
        (void)add_box(box);
    }
    emp_check(agent_call("get_widget_tree", "{'all':true}") && agent_has("The list ends after 500 widgets"),
              "a long tree ends with a note");
    lv_obj_delete(box);
    emp_check(agent_call("get_widget_tree", "{'all':true}") && strstr(agent_answer()->json.text, "note") == NULL,
              "a short tree has no note");
}

static void check_windows(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 333}, &window) == EMP_OK, "a second window opens");
    emp_check(agent_find("'width':333") != 0U, "the tree has the widgets of all windows");
    emp_check(emp_window_close(window) == EMP_OK, "the second window closes");
}

static void check_theme(void)
{
    /* The values are those of docs/themes.md and Tailwind CSS. */
    emp_check(agent_call("get_theme", "{}") && agent_has("'step':4") && agent_has("'EMP_BACKGROUND':'#FFFFFFFF'") &&
                  agent_has("'EMP_RADIUS_4XL':32") && agent_has("'EMP_TEXT_BASE':[16,24]") &&
                  agent_has("'EMP_SHADOW_SM':[0,1,3,") && agent_has("'EMP_FONT_SANS':'Inter'"),
              "the theme has the names and the values of the tokens");
}

static void check_arguments(void)
{
    emp_check(!agent_call("fly", "{}") && agent_has_error("no tool \"fly\""), "an unknown tool is an error");
    emp_check(!agent_call("describe_widget", "{}") && agent_has_error("\"widget\" is missing"),
              "a missing argument is an error");
    emp_check(!agent_call("describe_widget", "{'widget':'5'}") && agent_has_error("the number of a widget"),
              "a wrong type is an error");
    emp_check(!agent_call("get_theme", "{'dark':true}") && agent_has_error("no argument \"dark\""),
              "an unknown argument is an error");
    emp_check(!agent_call("get_theme", "[]") && agent_has_error("not a JSON object"), "a list is an error");
    emp_check(!agent_call("get_theme", "{") && agent_has_error("not correct JSON"), "incomplete JSON is an error");
    emp_check(!agent_call("get_theme", "{} {}") && agent_has_error("not correct JSON"), "more text is an error");
    emp_check(!agent_call("describe_widget", "{'widget':0}") && agent_has_error("does not exist") &&
                  !agent_call("describe_widget", "{'widget':-1}") && agent_has_error("does not exist") &&
                  !agent_call("describe_widget", "{'widget':1e30}") && agent_has_error("does not exist"),
              "a number that no widget has is an error");
}

int main(void)
{
    emp_check(!agent_call("get_theme", "{}") && agent_answer()->error[0] != '\0', "a call before the start is an error");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_tree(emp_test_screen());
    check_on_off(emp_test_screen());
    check_slider(emp_test_screen());
    check_items(emp_test_screen());
    check_text_input(emp_test_screen());
    check_table(emp_test_screen());
    check_other_roles(emp_test_screen());
    check_long_tree(emp_test_screen());
    check_windows();
    check_theme();
    check_arguments();
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
