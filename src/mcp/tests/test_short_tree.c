/* The short widget tree: one line for each component and each text, and the search by role and name. */

#include "agent.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Compares the full text of the tree. expected has ' in place of ", and # in place of the number of each widget. */
static bool lists(const char *arguments, const char *expected)
{
    char actual[1024];
    size_t length = 0;
    if (!agent_call("get_widget_tree", "%s", arguments)) {
        (void)printf("Error: %s\n", agent_answer()->error);
        return false;
    }
    bool is_number = true;
    for (const char *text = agent_text(); *text != '\0' && length < sizeof(actual) - 1U; text++) {
        if (is_number && *text >= '0' && *text <= '9') {
            continue;
        }
        const char character = *text == '"' ? '\'' : *text;
        actual[length++] = is_number && character == ' ' ? '#' : character;
        is_number = character == '\n';
    }
    actual[length] = '\0';
    const bool is_equal = strcmp(actual, expected) == 0;
    if (!is_equal) {
        (void)printf("Expected:\n%s\nGot:\n%s\n", expected, actual);
    }
    return is_equal;
}

static lv_obj_t *add_page(void)
{
    static const emp_style_t page = {.name = "page", .flow = EMP_COLUMN, .gap = 2, .w = EMP_FULL, .h = EMP_FIT};
    return emp_box_create(emp_test_screen(), &(emp_box_desc_t){.style = &page});
}

static void check_lines(void)
{
    static const char *const sizes[] = {"Small", "Large"};
    lv_obj_t *page = add_page();
    lv_obj_t *button = emp_button_create(page, &(emp_button_desc_t){.text = "Save", .disabled = true});
    emp_check(emp_label_create(page, &(emp_label_desc_t){.text = "Two\nlines"}) != NULL &&
                  emp_switch_create(page, &(emp_switch_desc_t){.text = "Dark theme"}) != NULL &&
                  emp_checkbox_create(page, &(emp_checkbox_desc_t){.text = "News", .checked = true}) != NULL &&
                  emp_select_create(page, &(emp_select_desc_t){.items = sizes, .item_count = 2, .selected = 1,
                                                               .accessible_name = "Size"}) != NULL &&
                  emp_text_input_create(page, &(emp_text_input_desc_t){.text = "Ada", .accessible_name = "Name",
                                                                       .read_only = true}) != NULL,
              "the app has components");
    emp_check(lists("{}", "#button 'Save' disabled\n"
                          "#label 'Two\\u000Alines'\n"
                          "#switch 'Dark theme' {'value':false}\n"
                          "#checkbox 'News' {'value':true}\n"
                          "#select 'Size' {'value':1,'item':'Large'}\n"
                          "#text_input 'Name' {'value':'Ada'} read_only"),
              "each component has one line without its inner parts");
    emp_check(agent_call("get_widget_tree", "{'role':'button'}"), "the agent looks for the button");
    const unsigned int number = (unsigned int)strtoul(agent_text(), NULL, 10);
    emp_check(agent_call("describe_widget", "{'widget':%u}", number) && agent_widget() == number,
              "describe_widget accepts the number of a line");
    lv_obj_set_hidden(page, true);
    char arguments[64];
    (void)snprintf(arguments, sizeof(arguments), "{\"widget\":%u}", number);
    emp_check(lists(arguments, "#button 'Save' disabled hidden"), "a widget in a hidden widget is hidden");
    lv_obj_delete(button);
    lv_obj_delete(page);
}

static void check_texts(void)
{
    static const emp_tab_t pages[] = {{.text = "General"}, {.text = "Network"}};
    lv_obj_t *page = add_page();
    lv_obj_t *text = lv_label_create(page);
    lv_label_set_text(text, "Plain");
    emp_check(emp_label_create(page, &(emp_label_desc_t){.text = "ALT 200", .accessible_name = "Altitude"}) != NULL,
              "a label has a name that is not its text");
    lv_obj_t *item = emp_box_create(page, NULL);
    lv_label_set_text(lv_label_create(item), "Open");
    lv_label_set_text(lv_label_create(item), "Ctrl+O");
    emp_check(emp_accessibility_set(item, EMP_ROLE_BUTTON, "Open") == EMP_OK, "the app has its own button");
    lv_obj_t *tabs = emp_tabs_create(page, &(emp_tabs_desc_t){.tabs = pages, .tab_count = 2, .accessible_name = "Pages"});
    emp_check(tabs != NULL && emp_label_create(emp_tabs_panel(tabs, 1), &(emp_label_desc_t){.text = "Address"}) != NULL,
              "the app has tabs");
    emp_check(lists("{}", "#label 'Plain'\n"
                          "#label 'Altitude' {'text':'ALT 200'}\n"
                          "#button 'Open'\n"
                          "#label 'Ctrl+O'\n"
                          "#tabs 'Pages' {'value':0,'item':'General'}\n"
                          "#label 'General'\n"
                          "#label 'Network'\n"
                          "#label 'Address' hidden"),
              "the tree has each text that is not a part of the line before");
    lv_obj_delete(page);
}

static void check_top_layer(void)
{
    static const char *const sizes[] = {"Small", "Large"};
    lv_obj_t *dialog = emp_dialog_create(emp_test_screen(), &(emp_dialog_desc_t){.title = "Delete?", .text = "Not possible to undo"});
    emp_check(dialog != NULL && emp_button_create(emp_dialog_content(dialog), &(emp_button_desc_t){.text = "Delete"}) != NULL,
              "a dialog is open");
    emp_check(lists("{}", "#dialog 'Delete?'\n#label 'Not possible to undo'\n#button 'Delete'"),
              "the tree has the dialog and its content");
    lv_obj_delete(dialog);
    lv_obj_t *select = emp_select_create(emp_test_screen(), &(emp_select_desc_t){.items = sizes, .item_count = 2,
                                                                               .accessible_name = "Size"});
    emp_check(select != NULL && emp_test_run(0) == EMP_OK && emp_test_click(select) == EMP_OK && emp_test_run(300) == EMP_OK,
              "the user opens a select");
    emp_check(agent_call("get_widget_tree", "{'name':'Small'}") && strstr(agent_text(), "label \"Small\"") != NULL,
              "the agent finds an item of the open list");
    lv_obj_delete(select);
}

static void check_search(void)
{
    lv_obj_t *page = add_page();
    emp_check(emp_button_create(page, &(emp_button_desc_t){.text = "Save"}) != NULL &&
                  emp_button_create(page, &(emp_button_desc_t){.text = "Save all"}) != NULL &&
                  emp_label_create(page, &(emp_label_desc_t){.text = "Save"}) != NULL,
              "the app has components");
    emp_check(lists("{\"role\":\"button\"}", "#button 'Save'\n#button 'Save all'"), "the agent finds each button");
    emp_check(lists("{\"name\":\"Save\"}", "#button 'Save'\n#label 'Save'"), "a part of a name does not fit");
    emp_check(lists("{\"name\":\"Save\",\"role\":\"label\"}", "#label 'Save'"), "both arguments must fit");
    emp_check(lists("{\"name\":\"Load\"}", "No widget fits."), "an empty result says so");
    emp_check(agent_call("get_widget_tree", "{'role':'label','name':'Save all','all':true}") &&
                  agent_has("'type':'lv_label','text':'Save all'") && strstr(agent_answer()->json.text, "component") == NULL,
              "with all, the search also finds the inner parts");
    emp_check(!agent_call("get_widget_tree", "{'role':'knob'}") && agent_has_error("no role \"knob\"") &&
                  agent_has_error("text_input"),
              "an unknown role is an error that names the roles");
    lv_obj_delete(page);
}

static void check_limit(void)
{
    lv_obj_t *page = add_page();
    for (int i = 0; i < 500; i++) {
        lv_label_set_text(lv_label_create(page), "Row");
    }
    emp_check(agent_call("get_widget_tree", "{}") && strstr(agent_text(), "The list ends") == NULL,
              "500 lines have no note");
    lv_label_set_text(lv_label_create(page), "Last");
    emp_check(agent_call("get_widget_tree", "{}") && strstr(agent_text(), "\nThe list ends after 500 widgets") != NULL &&
                  strstr(agent_text(), "Last") == NULL,
              "a longer tree ends with a note");
    emp_check(lists("{\"name\":\"Last\"}", "#label 'Last'"), "the search finds a widget behind the limit");
    lv_obj_delete(page);
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(lists("{}", "No widget fits."), "an empty window has no line");
    check_lines();
    check_texts();
    check_top_layer();
    check_search();
    check_limit();
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
