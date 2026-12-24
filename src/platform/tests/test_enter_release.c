/* The callback for the press of Enter changes the widget, and then the user releases the key. */

#include <empennage/key.h>
#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stddef.h>

typedef struct app {
    void (*change)(lv_obj_t *button, struct app *app); /* runs at the press */
    unsigned int clicks;
    unsigned int lost_presses;
    unsigned int deletes;
    emp_window_t *window; /* the second window */
} app_t;

static void receive(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    const lv_event_code_t code = lv_event_get_code(event);
    app->clicks += code == LV_EVENT_CLICKED ? 1U : 0U;
    app->lost_presses += code == LV_EVENT_PRESS_LOST ? 1U : 0U;
    app->deletes += code == LV_EVENT_DELETE ? 1U : 0U;
}

/* The last callback of the button, because it can delete the button */
static void receive_press(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    if (app->change != NULL) {
        app->change(lv_event_get_current_target_obj(event), app);
    }
}

/* Returns the group that receives the keys of the display. */
static lv_group_t *keyboard_group(const lv_display_t *display)
{
    for (lv_indev_t *device = lv_indev_get_next(NULL); device != NULL; device = lv_indev_get_next(device)) {
        if (lv_indev_get_type(device) == LV_INDEV_TYPE_KEYPAD && lv_indev_get_display(device) == display) {
            return lv_indev_get_group(device);
        }
    }
    return NULL;
}

static void open_second_window(app_t *app)
{
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &app->window) == EMP_OK,
              "a second window opens");
}

static lv_obj_t *add_button(app_t *app, lv_event_code_t code)
{
    lv_obj_t *button = lv_button_create(emp_test_screen());
    lv_group_add_obj(keyboard_group(lv_obj_get_display(button)), button);
    lv_group_focus_obj(button);
    emp_check(lv_obj_add_event_cb(button, receive, LV_EVENT_ALL, app) != NULL &&
                  lv_obj_add_event_cb(button, receive_press, code, app) != NULL,
              "the button accepts the callbacks");
    return button;
}

/* --- What the press does --- */

static void delete_button(lv_obj_t *button, app_t *app)
{
    app->change = NULL;
    lv_obj_delete(button);
}

static void disable_button(lv_obj_t *button, app_t *app)
{
    app->change = NULL;
    lv_obj_add_state(button, LV_STATE_DISABLED);
}

/* The button stays in the focus group of the first window. */
static void move_button(lv_obj_t *button, app_t *app)
{
    app->change = NULL;
    lv_obj_set_parent(button, emp_window_screen(app->window));
}

static void move_button_and_focus(lv_obj_t *button, app_t *app)
{
    move_button(button, app);
    lv_group_add_obj(keyboard_group(lv_obj_get_display(button)), button);
}

static void close_window(lv_obj_t *button, app_t *app)
{
    (void)button;
    app->change = NULL;
    emp_check(emp_window_close(app->window) == EMP_OK, "the callback closes the window");
}

/* --- Tests --- */

static void press_enter(void)
{
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && emp_test_run(100) == EMP_OK, "the user presses Enter");
}

static void check_delete(lv_event_code_t code)
{
    app_t app = {.change = delete_button};
    (void)add_button(&app, code);
    press_enter();
    emp_check(app.deletes == 1U && app.clicks == 0U && app.lost_presses == 0U,
              "a widget that the press deleted gets no event from the release");
    app_t other = {.change = delete_button};
    app_t next = {0};
    (void)add_button(&other, code);
    lv_obj_t *next_button = lv_button_create(emp_test_screen());
    lv_group_add_obj(keyboard_group(lv_obj_get_display(next_button)), next_button);
    emp_check(lv_obj_add_event_cb(next_button, receive, LV_EVENT_ALL, &next) != NULL, "the button accepts a callback");
    press_enter();
    emp_check(other.deletes == 1U && next.clicks == 0U, "the release does not click the widget that has the focus now");
    lv_obj_clean(emp_test_screen());
}

static void check_disable(lv_event_code_t code)
{
    app_t app = {.change = disable_button};
    lv_obj_t *button = add_button(&app, code);
    press_enter();
    emp_check(app.clicks == 0U && !lv_obj_has_state(button, LV_STATE_PRESSED),
              "a widget that the press disabled gets no click, and its pressed state ends");
    lv_obj_remove_state(button, LV_STATE_DISABLED);
    press_enter();
    emp_check(app.clicks == 1U, "Enter clicks the widget after the app enabled it again");
    lv_obj_clean(emp_test_screen());
}

static void check_move(lv_event_code_t code)
{
    app_t app = {.change = move_button};
    open_second_window(&app);
    lv_obj_t *button = add_button(&app, code);
    press_enter();
    emp_check(!lv_obj_has_state(button, LV_STATE_PRESSED), "the release reaches a widget that moved");
    emp_check(emp_window_close(app.window) == EMP_OK && emp_test_run(100) == EMP_OK && app.deletes == 1U,
              "the widget closes with its new window");

    app = (app_t){.change = move_button_and_focus};
    open_second_window(&app);
    button = add_button(&app, code);
    press_enter();
    emp_check(app.clicks == 0U && !lv_obj_has_state(button, LV_STATE_PRESSED),
              "a widget that gets the keys of a different window gets no click");
    emp_check(emp_window_close(app.window) == EMP_OK && emp_test_run(100) == EMP_OK && app.deletes == 1U,
              "the widget closes with its new window");
}

static void check_close(lv_event_code_t code)
{
    app_t app = {.change = close_window};
    open_second_window(&app);
    emp_check(emp_test_select_window(app.window) == EMP_OK, "the user selects the second window");
    (void)add_button(&app, code);
    (void)emp_test_key(LV_KEY_ENTER, 0); /* The release comes after the end of the window, thus it is an error. */
    emp_check(app.deletes == 1U && app.clicks == 0U, "the press can close the window");
    emp_check(emp_test_select_window(NULL) == EMP_OK && emp_test_run(100) == EMP_OK, "the first window still works");
}

int main(void)
{
    /* LVGL sends both events for the press, and the key is the first one. */
    static const lv_event_code_t codes[] = {LV_EVENT_KEY, LV_EVENT_PRESSED};
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) {
        check_delete(codes[i]);
        check_disable(codes[i]);
        check_move(codes[i]);
        check_close(codes[i]);
    }
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
