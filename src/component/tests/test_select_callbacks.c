/* The app deletes the select, its parent or its window, or stops the app, in each callback and while the list is open. Run
 * it with the address sanitizer. */

#include "select_app.h"

typedef enum action {
    DELETE_SELECT,
    DELETE_PARENT,
    CLOSE_WINDOW,
    STOP_APP,
    DISABLE_SELECT,
    SET_SELECTED,
    ACTION_COUNT
} action_t;

typedef enum input {
    MOUSE,
    ENTER,
    SPACE,
    INPUT_COUNT
} input_t;

typedef struct app {
    action_t action;
    lv_obj_t *box;
    lv_obj_t *select;
    emp_window_t *window;
    uint32_t calls;
    lv_event_code_t code; /* the event of the select in which the app acts */
} app_t;

static const char *const items[] = {"One", "Two", "Three"};

static bool has_stopped(const app_t *app)
{
    return app->action == STOP_APP;
}

static bool has_window(const app_t *app)
{
    return app->action != STOP_APP && app->action != CLOSE_WINDOW;
}

static void act(app_t *app)
{
    app->calls++;
    switch (app->action) {
    case DELETE_SELECT:
        lv_obj_delete(app->select);
        break;
    case DELETE_PARENT:
        lv_obj_delete(app->box);
        break;
    case CLOSE_WINDOW:
        emp_check(emp_window_close(app->window) == EMP_OK, "the app closes the window");
        break;
    case STOP_APP:
        emp_check(emp_stop() == EMP_OK, "the app stops");
        break;
    case DISABLE_SELECT:
        lv_obj_set_state(app->select, LV_STATE_DISABLED, true);
        break;
    default:
        emp_check(emp_select_set_selected(app->select, 2) == EMP_OK, "the app selects an item");
        break;
    }
}

static void on_change(lv_obj_t *select, uint32_t index, void *user_data)
{
    app_t *app = user_data;
    emp_check(index == 1U && select == app->select, "the callback reports the item");
    if (app->code == LV_EVENT_VALUE_CHANGED) {
        act(app);
    }
}

/* A second window has the select, thus the test can close it. */
static void start(app_t *app)
{
    if (has_stopped(app)) {
        emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    }
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 400, .height = 300}, &app->window) == EMP_OK &&
                  emp_test_select_window(app->window) == EMP_OK,
              "a window opens");
    app->box = lv_obj_create(emp_test_screen());
    lv_obj_set_size(app->box, 300, 100);
    app->select = emp_select_create(app->box, &(emp_select_desc_t){.items = items,
                                                                   .item_count = 3,
                                                                   .on_change = on_change,
                                                                   .user_data = app});
    emp_check(app->select != NULL && emp_test_run(0) == EMP_OK, "the app creates a select");
}

static void finish(const app_t *app)
{
    if (has_stopped(app)) {
        emp_check(emp_test_stop() == EMP_ERROR_NOT_STARTED, "the app stopped after the callback");
        return;
    }
    if (has_window(app)) {
        emp_check(emp_test_run(20) == EMP_OK && emp_test_mouse_move(5, 5) == EMP_OK, "the window works");
        select_app_key(LV_KEY_NEXT);
        emp_check(emp_test_run(20) == EMP_OK && emp_window_close(app->window) == EMP_OK, "the window closes");
    }
    emp_check(emp_test_select_window(NULL) == EMP_OK && emp_test_run(20) == EMP_OK, "the first window works");
}

/* The app can close the window at a press. The release then has no window. */
static void open_with(const app_t *app, input_t input)
{
    if (input == MOUSE) {
        (void)emp_test_click(app->select);
        return;
    }
    lv_group_focus_obj(app->select);
    (void)(input == ENTER ? emp_test_key(LV_KEY_ENTER, 0) : emp_test_text(" "));
}

static void select_with(input_t input)
{
    if (input == MOUSE) {
        emp_check(emp_test_run(0) == EMP_OK, "the list is visible");
        (void)emp_test_click(select_app_row("Two"));
        return;
    }
    select_app_key(LV_KEY_DOWN);
    (void)(input == ENTER ? emp_test_key(LV_KEY_ENTER, 0) : emp_test_text(" "));
}

/* --- In on_change --- */

static void check_change(action_t action, input_t input)
{
    app_t app = {.action = action, .code = LV_EVENT_VALUE_CHANGED};
    start(&app);
    open_with(&app, input);
    emp_check(select_app_list() != NULL, "the list opens");
    select_with(input);
    emp_check(app.calls == 1U, "on_change runs one time");
    if (has_window(&app)) {
        emp_check(select_app_list() == NULL, "the list is closed");
    }
    finish(&app);
}

/* --- In the events of the focus and of the click --- */

static void act_in_event(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    if (app->calls == 0U) {
        act(app);
    }
}

/* The select loses the focus when its list opens, and gets it back when the list closes. */
static void check_event(action_t action, lv_event_code_t code, input_t input, uint32_t close_key)
{
    app_t app = {.action = action, .code = code};
    start(&app);
    lv_group_focus_obj(app.select);
    if (code == LV_EVENT_FOCUSED) {
        open_with(&app, input);
        emp_check(select_app_list() != NULL, "the list opens");
    }
    emp_check(lv_obj_add_event_cb(app.select, act_in_event, code, &app) != NULL, "the app adds a callback");
    if (code != LV_EVENT_FOCUSED) {
        open_with(&app, input);
    } else if (close_key != 0U) {
        (void)emp_test_key(close_key, 0);
    } else {
        select_with(input);
    }
    emp_check(app.calls == 1U, "the event runs");
    finish(&app);
}

/* --- While the list is open --- */

static void check_outside(action_t action)
{
    app_t app = {.action = action};
    start(&app);
    open_with(&app, ENTER);
    select_app_key(LV_KEY_DOWN);
    emp_check(select_app_list() != NULL && emp_test_run(0) == EMP_OK, "the list is open");
    act(&app);
    if (has_window(&app)) {
        emp_check((select_app_list() != NULL) == (action == SET_SELECTED), "the list closes with its select");
        emp_check(emp_test_run(20) == EMP_OK, "the window draws");
    }
    finish(&app);
}

static void act_in_timer(lv_timer_t *timer)
{
    act(lv_timer_get_user_data(timer));
}

static void check_timer(action_t action)
{
    app_t app = {.action = action};
    start(&app);
    open_with(&app, MOUSE);
    lv_timer_t *timer = lv_timer_create(act_in_timer, 10, &app);
    lv_timer_set_repeat_count(timer, 1);
    emp_check(emp_test_run(50) == EMP_OK && app.calls == 1U, "the timer runs");
    finish(&app);
}

/* An app can delete the widgets of the top layer. */
static void check_clean(void)
{
    app_t app = {.action = SET_SELECTED};
    start(&app);
    open_with(&app, ENTER);
    lv_obj_clean(select_app_body());
    select_app_key(LV_KEY_DOWN);
    emp_check(emp_test_run(20) == EMP_OK, "a list without rows does nothing");
    lv_obj_clean(select_app_list());
    select_app_key(LV_KEY_DOWN);
    emp_check(emp_test_run(20) == EMP_OK, "a list without a body does nothing");
    lv_obj_clean(lv_display_get_layer_top(lv_obj_get_display(app.select)));
    emp_check(emp_test_run(20) == EMP_OK && select_app_list() == NULL, "the app deletes the list");
    open_with(&app, ENTER);
    emp_check(select_app_row("Three") != NULL, "the list opens again");
    finish(&app);
}

int main(void)
{
    static const uint32_t close_keys[] = {0, LV_KEY_ESC, LV_KEY_NEXT};
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    for (int action = 0; action < ACTION_COUNT; action++) {
        if (action == STOP_APP) {
            continue;
        }
        for (int input = 0; input < INPUT_COUNT; input++) {
            check_change((action_t)action, (input_t)input);
            check_event((action_t)action, LV_EVENT_DEFOCUSED, (input_t)input, 0);
            check_event((action_t)action, LV_EVENT_CLICKED, (input_t)input, 0);
            for (size_t i = 0; i < sizeof(close_keys) / sizeof(close_keys[0]); i++) {
                check_event((action_t)action, LV_EVENT_FOCUSED, (input_t)input, close_keys[i]);
            }
        }
        check_outside((action_t)action);
        check_timer((action_t)action);
    }
    check_clean();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    for (int input = 0; input < INPUT_COUNT; input++) {
        check_change(STOP_APP, (input_t)input);
        check_event(STOP_APP, LV_EVENT_DEFOCUSED, (input_t)input, 0);
        check_event(STOP_APP, LV_EVENT_FOCUSED, (input_t)input, LV_KEY_ESC);
    }
    check_timer(STOP_APP);
    return emp_check_exit_code();
}
