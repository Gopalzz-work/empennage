/* The list of the widgets, the numbers of the widgets, the theme, and wrong arguments. */

#include "agent.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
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
    emp_check(agent_call("get_widget_tree", "{'widget':%u}", (unsigned int)button_number) &&
                  agent_widget() == button_number && strstr(agent_answer()->json.text, "card") == NULL,
              "an agent can list a part of the tree, and the numbers stay the same");

    lv_obj_delete(button);
    emp_check(!agent_call("get_widget_tree", "{'widget':%u}", (unsigned int)button_number) &&
                  agent_has_error("does not exist"),
              "a deleted widget has no number any more");
    button = emp_button_create(box, &(emp_button_desc_t){.text = "New"});
    emp_check(button != NULL && agent_find("'component':'button'") > button_number, "a new widget has a new number");
    lv_obj_set_hidden(box, true);
    emp_check(agent_find("'hidden':true") == box_number, "the tree shows hidden widgets");
    lv_obj_delete(box);
}

static void check_long_tree(lv_obj_t *screen)
{
    lv_obj_t *box = add_box(screen);
    for (int i = 0; i < 600; i++) {
        (void)add_box(box);
    }
    emp_check(agent_call("get_widget_tree", "{}") && agent_has("The list ends after 500 widgets"),
              "a long tree ends with a note");
    lv_obj_delete(box);
    emp_check(agent_call("get_widget_tree", "{}") && strstr(agent_answer()->json.text, "note") == NULL,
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
    check_long_tree(emp_test_screen());
    check_windows();
    check_theme();
    check_arguments();
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
