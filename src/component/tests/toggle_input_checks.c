#include "toggle_checks.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static const toggle_api_t *api;

typedef struct app {
    unsigned int changes;
    lv_obj_t *changed;
    bool on; /* the value that the callback received */
    emp_window_t *window;
} app_t;

static void count_change(lv_obj_t *toggle, bool on, void *user_data)
{
    app_t *app = user_data;
    app->changes++;
    app->changed = toggle;
    app->on = on;
    emp_check(api->is_on(toggle) == on, "the component has the new value before the callback runs");
}

static lv_obj_t *add(lv_obj_t *parent, void (*on_change)(lv_obj_t *toggle, bool on, void *user_data), app_t *app)
{
    lv_obj_t *toggle = api->create(parent, &(toggle_desc_t){
                                               .text = "Autopilot",
                                               .on_change = on_change,
                                               .user_data = app,
                                           });
    emp_check(toggle != NULL && emp_test_run(0) == EMP_OK, "the app creates the component");
    return toggle;
}

/* --- The user --- */

typedef enum input {
    MOUSE,
    MOUSE_ON_TEXT,
    TOUCH,
    SPACE,
    INPUT_COUNT
} input_t;

static const char *const input_names[INPUT_COUNT] = {
    [MOUSE] = "the mouse changes the value one time",
    [MOUSE_ON_TEXT] = "a click on the text changes the value one time",
    [TOUCH] = "a finger changes the value one time",
    [SPACE] = "Space changes the value one time",
};

static emp_result_t click_at(float x, float y)
{
    emp_result_t result = emp_test_mouse_move(x, y);
    result = result == EMP_OK ? emp_test_mouse_button(true) : result;
    return result == EMP_OK ? emp_test_mouse_button(false) : result;
}

/* The component is at the left top corner of the window, and its text ends near x = 100. A key goes to the component
 * because it has the focus. */
static void change_with(input_t input)
{
    emp_result_t result = EMP_OK;
    switch (input) {
    case MOUSE:
        result = click_at(8, 12);
        break;
    case MOUSE_ON_TEXT:
        result = click_at(80, 12);
        break;
    case TOUCH:
        result = emp_test_touch(1, true, 8, 12);
        result = result == EMP_OK ? emp_test_touch(1, false, 8, 12) : result;
        break;
    default:
        result = emp_test_text(" ");
        break;
    }
    emp_check(result == EMP_OK && emp_test_run(20) == EMP_OK, "the app handles the input");
}

static void check_inputs(void)
{
    app_t app = {0};
    lv_obj_t *toggle = add(emp_test_screen(), count_change, &app);
    for (int input = 0; input < INPUT_COUNT; input++) {
        app = (app_t){0};
        change_with((input_t)input);
        emp_check(app.changes == 1U && app.changed == toggle && app.on && api->is_on(toggle), input_names[input]);
        change_with((input_t)input);
        emp_check(app.changes == 2U && !app.on && !api->is_on(toggle), "the same input changes the value back");
    }

    lv_obj_set_state(toggle, LV_STATE_DISABLED, true);
    app.changes = 0;
    for (int input = 0; input < INPUT_COUNT; input++) {
        change_with((input_t)input);
    }
    emp_check(app.changes == 0U && !api->is_on(toggle), "the user cannot change a disabled component");
    emp_check(api->set(toggle, true) == EMP_OK && api->is_on(toggle), "the app can change a disabled component");
    lv_obj_delete(toggle);
}

static void count_press(lv_event_t *event)
{
    unsigned int *presses = lv_event_get_user_data(event);
    (*presses)++;
}

static void check_keys(void)
{
    app_t app = {0};
    lv_obj_t *toggle = add(emp_test_screen(), count_change, &app);
    lv_group_focus_obj(toggle);
    emp_check(emp_test_hold_text(" ", 10) == EMP_OK && app.changes == 1U && app.on,
              "a held Space key changes the value one time");
    emp_check(emp_test_text(" ") == EMP_OK && app.changes == 2U, "the next press of Space changes the value again");

    /* The component gets the state in its own handler, which runs before this callback. */
    unsigned int presses = 0;
    emp_check(lv_obj_add_event_cb(toggle, count_press, LV_EVENT_STATE_CHANGED, &presses) != NULL,
              "the test counts the changes of the state");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && emp_test_run(20) == EMP_OK && app.changes == 2U,
              "Enter does not change the value");
    emp_check(presses == 0U, "Enter does not show the pressed state");
    emp_check(emp_test_text("a") == EMP_OK && emp_test_key(LV_KEY_RIGHT, 0) == EMP_OK &&
                  emp_test_key(LV_KEY_DOWN, 0) == EMP_OK && app.changes == 2U,
              "other keys do not change the value");
    lv_obj_delete(toggle);
}

static void check_cancel(void)
{
    app_t app = {0};
    lv_obj_t *toggle = add(emp_test_screen(), count_change, &app);
    emp_check(emp_test_mouse_move(8, 12) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  lv_obj_has_state(toggle, LV_STATE_PRESSED) && app.changes == 0U,
              "the value does not change before the release");
    emp_check(emp_test_mouse_move(300, 200) == EMP_OK && emp_test_mouse_button(false) == EMP_OK && app.changes == 0U,
              "a release outside of the component does not change the value");
    lv_obj_delete(toggle);
}

static void check_focus(void)
{
    app_t app = {0};
    lv_obj_t *first = add(emp_test_screen(), count_change, &app);
    lv_obj_t *second = add(emp_test_screen(), count_change, &app);
    lv_obj_set_pos(second, 0, 60);
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && lv_obj_has_state(first, LV_STATE_FOCUSED),
              "the first Tab goes to the first component");
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_run(1000) == EMP_OK &&
                  lv_obj_has_state(second, LV_STATE_FOCUSED) &&
                  lv_obj_get_style_outline_width(second, LV_PART_MAIN) == 2 &&
                  lv_obj_get_style_outline_width(first, LV_PART_MAIN) == 0,
              "Tab moves the focus to the next component and shows the ring");
    emp_check(emp_test_text(" ") == EMP_OK && app.changed == second, "the component with the ring gets the keys");
    lv_obj_clean(emp_test_screen());
}

/* --- What the callback can do --- */

static void delete_toggle(lv_obj_t *toggle, bool on, void *user_data)
{
    count_change(toggle, on, user_data);
    lv_obj_delete(toggle);
}

static void delete_parent(lv_obj_t *toggle, bool on, void *user_data)
{
    count_change(toggle, on, user_data);
    lv_obj_delete(lv_obj_get_parent(toggle));
}

static void close_window(lv_obj_t *toggle, bool on, void *user_data)
{
    const app_t *app = user_data;
    count_change(toggle, on, user_data);
    emp_check(emp_window_close(app->window) == EMP_OK, "the callback closes the window");
}

/* An app can refuse a value. */
static void refuse_change(lv_obj_t *toggle, bool on, void *user_data)
{
    count_change(toggle, on, user_data);
    emp_check(api->set(toggle, !on) == EMP_OK, "the callback sets the old value");
    lv_obj_set_state(toggle, LV_STATE_DISABLED, true);
}

static void check_callback(input_t input)
{
    static const emp_style_t box_style = {.w = 40, .h = 20};
    app_t app = {0};
    lv_obj_t *screen = emp_test_screen();
    lv_group_focus_obj(add(screen, delete_toggle, &app));
    change_with(input);
    emp_check(app.changes == 1U && lv_obj_get_child_count(screen) == 0U, "the callback can delete the component");

    app.changes = 0;
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &box_style) == EMP_OK, "the box accepts the style");
    lv_group_focus_obj(add(box, delete_parent, &app));
    change_with(input);
    emp_check(app.changes == 1U && lv_obj_get_child_count(screen) == 0U, "the callback can delete the parent");

    app.changes = 0;
    lv_obj_t *toggle = add(screen, refuse_change, &app);
    lv_group_focus_obj(toggle);
    change_with(input);
    emp_check(app.changes == 1U && !api->is_on(toggle) && lv_obj_has_state(toggle, LV_STATE_DISABLED),
              "the callback can refuse the value and disable the component");
    lv_obj_delete(toggle);
}

static void check_close(input_t input)
{
    app_t app = {0};
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &app.window) == EMP_OK &&
                  emp_test_select_window(app.window) == EMP_OK,
              "a second window opens");
    lv_group_focus_obj(add(emp_test_screen(), close_window, &app));
    change_with(input);
    emp_check(app.changes == 1U && emp_window_screen(app.window) == NULL, "the callback can close the window");
    emp_check(emp_test_select_window(NULL) == EMP_OK, "the test uses the first window again");
}

/* --- Memory --- */

static void check_steady_frame(void)
{
    app_t app = {0};
    lv_obj_t *toggle = add(emp_test_screen(), count_change, &app);
    change_with(MOUSE); /* The first frame with each value loads the glyphs. */
    change_with(MOUSE);
    const uint64_t before = emp_test_own_allocation_count();
    const uint32_t frames = emp_test_frame_count();
    for (int i = 0; i < 4; i++) {
        for (int input = 0; input < INPUT_COUNT; input++) {
            change_with((input_t)input);
        }
    }
    emp_check(app.changes == 18U && emp_test_frame_count() > frames, "the component draws its values");
    emp_check(emp_test_own_allocation_count() == before, "a change of the value allocates no memory");
    lv_obj_delete(toggle);
}

void check_toggle_input(const toggle_api_t *used_api)
{
    api = used_api;
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_inputs();
    check_keys();
    check_cancel();
    check_focus();
    for (int input = 0; input < INPUT_COUNT; input++) {
        check_callback((input_t)input);
        check_close((input_t)input);
    }
    check_steady_frame();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}
