/* An app opens and closes windows in any order, also in the callbacks of the windows. */

#include <emp_internal/input.h>
#include <empennage/display.h>
#include <empennage/limits.h>
#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>

enum { WINDOW_COUNT = 5 };

typedef struct item {
    emp_window_t *window;
    lv_obj_t *button;
    unsigned int clicks;
    unsigned int keys;
} item_t;

static void count_event(lv_event_t *event)
{
    item_t *item = lv_event_get_user_data(event);
    item->clicks += lv_event_get_code(event) == LV_EVENT_CLICKED ? 1U : 0U;
    item->keys += lv_event_get_code(event) == LV_EVENT_KEY ? 1U : 0U;
}

static void open_item(item_t *item)
{
    *item = (item_t){0};
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &item->window) == EMP_OK, "a window opens");
    lv_obj_t *screen = emp_window_screen(item->window);
    item->button = lv_button_create(screen);
    lv_obj_set_size(item->button, 100, 50);
    lv_group_add_obj(emp_display_focus_group(lv_obj_get_display(screen)), item->button);
    emp_check(lv_obj_add_event_cb(item->button, count_event, LV_EVENT_CLICKED, item) != NULL &&
                  lv_obj_add_event_cb(item->button, count_event, LV_EVENT_KEY, item) != NULL,
              "the button accepts callbacks");
}

/* The input of each open window reaches only this window. */
static void check_input(item_t *items)
{
    for (int i = 0; i < WINDOW_COUNT; i++) {
        if (items[i].window == NULL) {
            continue;
        }
        for (int k = 0; k < WINDOW_COUNT; k++) {
            items[k].clicks = 0;
            items[k].keys = 0;
        }
        emp_check(emp_test_select_window(items[i].window) == EMP_OK && emp_test_run(10) == EMP_OK &&
                      emp_test_click(items[i].button) == EMP_OK && emp_test_key(LV_KEY_LEFT, 0) == EMP_OK,
                  "the window accepts input");
        for (int k = 0; k < WINDOW_COUNT; k++) {
            const unsigned int expected = k == i ? 1U : 0U;
            emp_check(items[k].clicks == expected && items[k].keys == expected, "only one window gets the input");
        }
    }
    emp_check(emp_test_select_window(NULL) == EMP_OK, "the test selects the first window");
}

static void check_orders(void)
{
    static const int orders[][WINDOW_COUNT] = {{0, 1, 2, 3, 4}, {4, 3, 2, 1, 0}, {2, 0, 4, 1, 3}};
    for (size_t order = 0; order < sizeof(orders) / sizeof(orders[0]); order++) {
        item_t items[WINDOW_COUNT];
        for (int i = 0; i < WINDOW_COUNT; i++) {
            open_item(&items[i]);
        }
        for (int i = 0; i < WINDOW_COUNT; i++) {
            check_input(items);
            item_t *item = &items[orders[order][i]];
            emp_check(emp_window_close(item->window) == EMP_OK, "a window closes");
            item->window = NULL;
        }
        emp_check(emp_test_run(20) == EMP_OK, "the app runs without the windows");
    }
}

/* --- Callbacks --- */

static void close_two(lv_event_t *event)
{
    item_t *items = lv_event_get_user_data(event);
    emp_check(emp_window_close(items[1].window) == EMP_OK, "a callback closes a different window");
    emp_check(emp_window_close(items[0].window) == EMP_OK, "a callback closes its own window");
    emp_check(emp_window_close(items[0].window) == EMP_ERROR_INVALID_ARGUMENT, "a window closes only one time");
    open_item(&items[2]);
}

static void check_callback(void)
{
    item_t items[WINDOW_COUNT] = {0};
    open_item(&items[0]);
    open_item(&items[1]);
    emp_check(lv_obj_add_event_cb(items[0].button, close_two, LV_EVENT_CLICKED, items) != NULL,
              "the button accepts a callback");
    emp_check(emp_test_select_window(items[0].window) == EMP_OK && emp_test_run(10) == EMP_OK &&
                  emp_test_click(items[0].button) == EMP_OK,
              "the user clicks");
    emp_check(emp_window_screen(items[0].window) == NULL && emp_window_screen(items[1].window) == NULL,
              "both windows are closed");
    items[0].window = NULL;
    items[1].window = NULL;
    check_input(items);
    emp_check(emp_window_close(items[2].window) == EMP_OK, "the window of the callback closes");
}

/* LVGL deletes the widgets of a window when the window closes. The app then releases its data, and can close windows. */
static void close_at_delete(lv_event_t *event)
{
    item_t *items = lv_event_get_user_data(event);
    emp_check(emp_window_close(items[0].window) == EMP_ERROR_INVALID_ARGUMENT, "the window closes already");
    emp_check(emp_window_screen(items[0].window) == NULL, "the app cannot use it");
    emp_check(emp_window_close(items[1].window) == EMP_OK, "a deleted widget closes a different window");
}

static void check_delete(void)
{
    item_t items[WINDOW_COUNT] = {0};
    open_item(&items[0]);
    open_item(&items[1]);
    emp_check(lv_obj_add_event_cb(items[0].button, close_at_delete, LV_EVENT_DELETE, items) != NULL,
              "the button accepts a callback");
    emp_check(emp_window_close(items[0].window) == EMP_OK, "the window closes");
    emp_check(emp_window_screen(items[1].window) == NULL, "the other window is closed");
    emp_check(emp_test_run(20) == EMP_OK, "the app runs");
}

static bool close_itself(emp_window_t *window, void *user_data)
{
    unsigned int *requests = user_data;
    (*requests)++;
    emp_check(emp_window_close(window) == EMP_OK, "on_close closes the window itself");
    return *requests > 1U;
}

static void check_close_request(void)
{
    unsigned int requests = 0;
    const emp_window_desc_t desc = {.on_close = close_itself, .user_data = &requests};
    const emp_input_t close = {.kind = EMP_INPUT_CLOSE};
    for (unsigned int i = 1; i <= 2U; i++) {
        emp_window_t *window = NULL;
        emp_check(emp_window_open(&desc, &window) == EMP_OK && emp_window_input(window, &close) == EMP_OK,
                  "the user closes a window");
        emp_check(requests == i && emp_window_screen(window) == NULL, "the window is closed for both answers");
    }
}

static void close_all(lv_timer_t *timer)
{
    emp_window_t **windows = lv_timer_get_user_data(timer);
    for (int i = 0; i < EMP_WINDOWS_MAX - 1; i++) {
        emp_check(emp_window_close(windows[i]) == EMP_OK, "a timer closes a window");
    }
}

static void check_limit(void)
{
    emp_window_t *windows[EMP_WINDOWS_MAX] = {0};
    for (int round = 0; round < 2; round++) {
        for (int i = 0; i < EMP_WINDOWS_MAX - 1; i++) {
            emp_check(emp_window_open(&(emp_window_desc_t){.width = 10, .height = 10}, &windows[i]) == EMP_OK,
                      "windows open up to the limit");
        }
        emp_check(emp_window_open(NULL, &windows[EMP_WINDOWS_MAX - 1]) == EMP_ERROR_LIMIT_REACHED,
                  "one more window is an error");
        lv_timer_set_repeat_count(lv_timer_create(close_all, 1, windows), 1);
        emp_check(emp_test_run(20) == EMP_OK && emp_window_screen(windows[0]) == NULL, "all windows are closed");
    }
}

/* --- Stop --- */

static void open_at_delete(lv_event_t *event)
{
    emp_window_t *window = NULL;
    unsigned int *deleted = lv_event_get_user_data(event);
    (*deleted)++;
    emp_check(emp_window_open(NULL, &window) == EMP_ERROR_NOT_STARTED && window == NULL,
              "no window opens while the app stops");
}

int main(void)
{
    unsigned int deleted = 0;
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_orders();
    check_callback();
    check_delete();
    check_close_request();
    check_limit();
    emp_check(lv_obj_add_event_cb(lv_obj_create(emp_test_screen()), open_at_delete, LV_EVENT_DELETE, &deleted) != NULL,
              "the widget accepts a callback");
    emp_check(emp_test_stop() == EMP_OK && deleted == 1U, "the test app stops");
    emp_check(emp_test_start(NULL) == EMP_OK && emp_test_stop() == EMP_OK, "the app starts again");
    return emp_check_exit_code();
}
