/* The tool wait_for: it answers when a condition is true or when its time is over. The time is that of the testkit. */

#include "agent.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

/* Returns true if the last call has no answer after this time. */
static bool still_waits(uint32_t milliseconds)
{
    return !agent_wait(milliseconds) && agent_answer()->is_waiting;
}

/* Returns true if the last call has an answer now, and the condition was true. */
static bool ends(const char *condition)
{
    return agent_wait(100) && agent_has("'result':'condition_true'") && agent_has(condition);
}

static void check_exists(void)
{
    emp_check(agent_call("wait_for", "{'until':'exists','role':'button','name':'Save'}") && still_waits(1000),
              "the agent waits for a widget that does not exist");
    lv_obj_t *label = emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "Save"});
    emp_check(label != NULL && still_waits(200), "a widget with a different role does not end the wait");
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Save"});
    emp_check(button != NULL && ends("{'condition':'exists',"), "the new widget ends the wait");
    const uint32_t number = agent_widget();
    emp_check(agent_call("describe_widget", "{'widget':%u}", (unsigned int)number), "the answer has the number of the widget");
    emp_check(agent_call("wait_for", "{'until':'exists','name':'Save'}") && ends("'milliseconds':0"),
              "a condition that is true already needs no time");

    lv_obj_set_hidden(button, true);
    emp_check(agent_call("wait_for", "{'until':'exists','role':'button','name':'Save'}") && still_waits(200),
              "a hidden widget does not exist for the agent");
    lv_obj_set_hidden(button, false);
    emp_check(ends("'exists'"), "the widget ends the wait when it becomes visible");
    lv_obj_delete(button);
    lv_obj_delete(label);
}

static void check_gone(void)
{
    lv_obj_t *box = emp_box_create(emp_test_screen(), NULL);
    emp_check(emp_label_create(box, &(emp_label_desc_t){.text = "Loading"}) != NULL, "the app loads data");
    emp_check(agent_call("wait_for", "{'until':'gone','role':'label','name':'Loading'}") && still_waits(500),
              "the agent waits while the widget exists");
    lv_obj_set_hidden(box, true);
    emp_check(ends("'gone'"), "a widget in a hidden widget is gone");
    lv_obj_set_hidden(box, false);
    emp_check(agent_call("wait_for", "{'until':'gone','name':'Loading'}") && still_waits(100), "the widget is there again");
    lv_obj_delete(box);
    emp_check(ends("'gone'"), "a deleted widget is gone");
}

/* The component has a different value first. */
static void check_value(const char *name, const char *value, lv_obj_t *widget, void (*change)(lv_obj_t *widget))
{
    emp_check(widget != NULL &&
                  agent_call("wait_for", "{'until':'value','name':'%s','value':'%s'}", name, value) && still_waits(100),
              name);
    change(widget);
    emp_check(ends("'value'"), name);
    lv_obj_delete(widget);
}

static void set_label(lv_obj_t *widget)
{
    emp_check(emp_label_set_text(widget, "200 ft") == EMP_OK, "the label changes");
}

static void set_switch(lv_obj_t *widget)
{
    emp_check(emp_switch_set_on(widget, true) == EMP_OK, "the switch changes");
}

static void set_slider(lv_obj_t *widget)
{
    emp_check(emp_slider_set_value(widget, 0.1) == EMP_OK, "the slider changes");
}

static void set_input(lv_obj_t *widget)
{
    emp_check(emp_text_input_set_text(widget, "") == EMP_OK, "the text input changes");
}

static void set_select(lv_obj_t *widget)
{
    emp_check(emp_select_set_selected(widget, 1) == EMP_OK, "the select changes");
}

static void check_values(void)
{
    static const char *const sizes[] = {"Small", "Large"};
    lv_obj_t *screen = emp_test_screen();
    check_value("Altitude", "200 ft",
                emp_label_create(screen, &(emp_label_desc_t){.text = "100 ft", .accessible_name = "Altitude"}), set_label);
    check_value("Dark", "true", emp_switch_create(screen, &(emp_switch_desc_t){.text = "Dark"}), set_switch);
    check_value("Volume", "0.1",
                emp_slider_create(screen, &(emp_slider_desc_t){.min = 0, .max = 1, .step = 0.1, .value = 0.5,
                                                               .accessible_name = "Volume"}),
                set_slider);
    check_value("Name", "",
                emp_text_input_create(screen, &(emp_text_input_desc_t){.text = "Ada", .accessible_name = "Name"}), set_input);
    check_value("Size", "Large",
                emp_select_create(screen, &(emp_select_desc_t){.items = sizes, .item_count = 2, .accessible_name = "Size"}),
                set_select);
}

static void check_transition(void)
{
    static const emp_style_t fade = {.bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = 500,
                                     .disabled = {.bg = EMP_RGB(0xFFFFFF)}};
    lv_obj_t *box = emp_box_create(emp_test_screen(), &(emp_box_desc_t){.style = &fade});
    emp_check(box != NULL && emp_test_run(100) == EMP_OK, "the app shows a box");
    emp_check(agent_call("wait_for", "{'until':'no_transition'}") && ends("'milliseconds':0"), "no transition runs");
    lv_obj_add_state(box, LV_STATE_DISABLED);
    emp_check(agent_call("wait_for", "{'until':'no_transition'}") && still_waits(400), "the agent waits for the transition");
    emp_check(agent_wait(200) && agent_has("{'condition':'no_transition','result':'condition_true'"),
              "the end of the transition ends the wait");
    lv_obj_delete(box);
}

static void check_time(void)
{
    lv_obj_t *input = emp_text_input_create(emp_test_screen(), &(emp_text_input_desc_t){.text = "Ada", .accessible_name = "Name"});
    emp_check(input != NULL &&
                  agent_call("wait_for", "{'until':'value','name':'Name','value':'Bob','milliseconds':300}") &&
                  still_waits(250) && agent_wait(100) && agent_has("{'condition':'value','result':'time_over'") &&
                  agent_has("'value':'Ada'"),
              "the wait ends after its time, and the answer has the value of that moment");
    emp_check(agent_call("wait_for", "{'until':'gone','name':'Name','milliseconds':0}") && agent_has("'time_over'"),
              "a time of 0 looks one time");
    emp_check(agent_call("wait_for", "{'until':'gone','name':'Name'}") && still_waits(7900) && agent_wait(200) &&
                  agent_has("'time_over'"),
              "without a time, the wait ends after 8 seconds");
    lv_obj_delete(input);
}

static void check_errors(void)
{
    emp_check(!agent_call("wait_for", "{'until':'exist','name':'Save'}") && agent_has_error("no_transition"),
              "an unknown condition is an error that names the conditions");
    emp_check(!agent_call("wait_for", "{'name':'Save'}") && agent_has_error("\"until\" is missing"), "a condition is necessary");
    emp_check(!agent_call("wait_for", "{'until':'gone'}") && agent_has_error("\"role\""), "a widget needs a role or a name");
    emp_check(!agent_call("wait_for", "{'until':'value','name':'Save'}") && agent_has_error("\"value\""),
              "a wait for a value needs the value");
    emp_check(!agent_call("wait_for", "{'until':'exists','name':'Save','value':'On'}") && agent_has_error("\"value\""),
              "a value for a different condition is an error");
    emp_check(!agent_call("wait_for", "{'until':'no_transition','name':'Save'}") && agent_has_error("no_transition"),
              "the wait for the transitions has no widget");
    emp_check(!agent_call("wait_for", "{'until':'exists','role':'knob'}") && agent_has_error("no role"), "a role must exist");
    emp_check(!agent_call("wait_for", "{'until':'exists','name':'Save','milliseconds':8001}") && agent_has_error("8000") &&
                  !agent_call("wait_for", "{'until':'exists','name':'Save','milliseconds':-1}") && agent_has_error("8000"),
              "a time above 8 seconds or below 0 is an error");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_exists();
    check_gone();
    check_values();
    check_transition();
    check_time();
    check_errors();
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
