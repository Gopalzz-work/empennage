/* What the app can do while dialogs are open: delete, close, and open more dialogs, also in more than one window. */

#include "dialog_tools.h"

#include <emp_internal/memory.h>

#include <stddef.h>

typedef enum action {
    CLOSE_DIALOG,
    DELETE_DIALOG,
    DELETE_PARENT,
    CLOSE_WINDOW,
    ACTION_COUNT
} action_t;

typedef struct app {
    action_t action;
    bool result; /* The callback returns it. */
    lv_obj_t *parent;
    emp_window_t *window;
    unsigned int calls;
    lv_obj_t *second;
} app_t;

static const emp_dialog_button_t one_button[] = {{.text = "OK", .variant = EMP_BUTTON_PRIMARY}};

static bool act(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    app_t *app = user_data;
    (void)index;
    app->calls++;
    switch (app->action) {
    case CLOSE_DIALOG:
        emp_check(emp_dialog_close(dialog) == EMP_OK, "the callback closes the dialog");
        break;
    case DELETE_DIALOG:
        lv_obj_delete(dialog);
        break;
    case DELETE_PARENT:
        lv_obj_delete(app->parent);
        break;
    default:
        emp_check(emp_window_close(app->window) == EMP_OK, "the callback closes the window");
        break;
    }
    return app->result;
}

static lv_obj_t *open_dialog(lv_obj_t *parent, const char *title,
                             bool (*on_select)(lv_obj_t *dialog, uint32_t index, void *user_data), app_t *app)
{
    lv_obj_t *dialog = emp_dialog_create(parent, &(emp_dialog_desc_t){
                                                     .title = title,
                                                     .buttons = one_button,
                                                     .button_count = 1,
                                                     .dismissible = true,
                                                     .on_select = on_select,
                                                     .user_data = app,
                                                 });
    emp_check(dialog != NULL && emp_test_run(0) == EMP_OK, "the dialog opens");
    return dialog;
}

static emp_window_t *open_window(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 400, .height = 300}, &window) == EMP_OK &&
                  emp_test_select_window(window) == EMP_OK,
              "a second window opens");
    return window;
}

/* --- Delete in the callback --- */

typedef enum input {
    MOUSE,
    ENTER,
    SPACE,
    ESCAPE,
    BESIDE,
    INPUT_COUNT
} input_t;

static void select_with(lv_obj_t *dialog, input_t input)
{
    switch (input) {
    case MOUSE:
        click_dialog_button(dialog, "OK");
        break;
    case ENTER:
        press(LV_KEY_NEXT, 0);
        press(LV_KEY_ENTER, 0);
        break;
    case SPACE:
        press(LV_KEY_NEXT, 0);
        emp_check(emp_test_text(" ") == EMP_OK, "the user presses Space");
        break;
    case ESCAPE:
        /* The callback can close the window at the press. The release then has no window. */
        (void)emp_test_key(LV_KEY_ESC, 0);
        break;
    default:
        click_at(2, 2);
        break;
    }
}

static void check_action(action_t action, input_t input, bool result)
{
    app_t app = {.action = action, .result = result};
    app.window = open_window();
    app.parent = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Open"});
    press(LV_KEY_NEXT, 0);
    lv_obj_t *dialog = open_dialog(app.parent, "First", act, &app);
    select_with(dialog, input);
    emp_check(app.calls == 1U, "the callback runs one time");
    if (action != CLOSE_WINDOW) {
        emp_check(open_dialogs() == 0U && emp_test_run(20) == EMP_OK, "the dialog is closed");
        press(LV_KEY_NEXT, 0);
        press(LV_KEY_ENTER, 0);
        emp_check(emp_window_close(app.window) == EMP_OK, "the window closes");
    }
    emp_check(emp_window_screen(app.window) == NULL && emp_test_select_window(NULL) == EMP_OK,
              "the test uses the first window again");
}

/* The parent is an ancestor, and the app deletes it outside of a callback of the dialog. */
static void check_parent(void)
{
    app_t app = {0};
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_t *button = emp_button_create(box, &(emp_button_desc_t){.text = "Open"});
    (void)open_dialog(button, "First", act, &app);
    lv_obj_delete(box);
    emp_check(open_dialogs() == 0U && app.calls == 0U, "the dialog closes with its parent, without a callback");
    (void)open_dialog(emp_test_screen(), "First", act, &app);
    lv_obj_clean(lv_display_get_layer_top(lv_obj_get_display(emp_test_screen())));
    emp_check(open_dialogs() == 0U, "the app can clean the top layer");
}

/* The parent of the dialog handles the event in which the app opens the dialog and deletes the parent. */
static void open_and_delete(lv_obj_t *button, void *user_data)
{
    app_t *app = user_data;
    app->calls++;
    for (int i = 0; i < 2; i++) {
        emp_check(emp_dialog_create(button, &(emp_dialog_desc_t){.title = "Orphan"}) != NULL, "a dialog opens");
    }
    if (app->action == DELETE_PARENT) {
        lv_obj_delete(button);
        app->parent = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "New"});
    }
}

static size_t callback_size; /* the memory that LVGL needs for one callback */

static bool read_size(size_t size)
{
    callback_size = callback_size == 0U ? size : callback_size;
    return false;
}

static bool fails_for_callback(size_t size)
{
    return size == callback_size;
}

static void ignore_event(lv_event_t *event)
{
    (void)event;
}

/* LVGL 9.6.1 does not survive each failed allocation, thus only the memory for a new callback is missing. */
static void find_callback_size(void)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    emp_check(lv_obj_add_event_cb(widget, ignore_event, LV_EVENT_REFRESH, NULL) != NULL, "the widget has a callback");
    emp_memory_simulate_failure(read_size);
    emp_check(lv_obj_add_event_cb(widget, ignore_event, LV_EVENT_READY, NULL) != NULL, "and one more");
    emp_memory_simulate_failure(NULL);
    lv_obj_delete(widget);
}

/* There is no memory for the callback that Empennage adds to the parent after the event. */
static void check_parent_without_memory(bool deletes_later)
{
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Open"});
    emp_check(emp_dialog_create(button, &(emp_dialog_desc_t){.title = "Orphan"}) != NULL, "a dialog opens");
    emp_memory_simulate_failure(fails_for_callback);
    for (int i = 0; i < 3; i++) {
        emp_check(emp_test_mouse_move(1, 1) == EMP_OK, "an event ends without memory");
    }
    emp_memory_simulate_failure(NULL);
    if (deletes_later) {
        emp_check(emp_test_run(20) == EMP_OK && open_dialogs() == 1U, "the dialog stays open with memory");
    }
    lv_obj_delete(button);
    emp_check(emp_test_run(20) == EMP_OK && open_dialogs() == 0U, "the dialog closes with its parent");
}

static lv_obj_t *add_opener(app_t *app)
{
    lv_obj_t *button = emp_button_create(
        emp_test_screen(), &(emp_button_desc_t){.text = "Open", .on_click = open_and_delete, .user_data = app});
    lv_group_focus_obj(button);
    return button;
}

static void check_parent_in_event(void)
{
    app_t app = {.action = DELETE_PARENT};
    (void)add_opener(&app);
    press(LV_KEY_ENTER, 0);
    emp_check(app.calls == 1U && open_dialogs() == 0U && lv_obj_is_valid(app.parent),
              "a dialog closes if its parent opens it and is deleted in the same event");
    press(LV_KEY_NEXT, 0);
    emp_check(lv_obj_has_state(app.parent, LV_STATE_FOCUS_KEY), "the UI has the keyboard again");
    lv_obj_delete(app.parent);
    app = (app_t){.action = CLOSE_DIALOG};
    lv_obj_t *button = add_opener(&app);
    press(LV_KEY_ENTER, 0);
    emp_check(app.calls == 1U && open_dialogs() == 2U, "the dialogs stay open if the parent stays");
    lv_obj_delete(button);
    emp_check(open_dialogs() == 0U, "the dialogs close with their parent later");
}

static void close_on_focus(lv_event_t *event)
{
    lv_obj_delete(lv_event_get_user_data(event));
}

/* LVGL still works with the focus group of the dialog when this callback returns. */
static void check_focus_callback(void)
{
    app_t app = {0};
    lv_obj_t *dialog = open_dialog(emp_test_screen(), "First", act, &app);
    lv_obj_t *first = emp_button_create(emp_dialog_content(dialog), &(emp_button_desc_t){.text = "A"});
    lv_obj_t *second = emp_button_create(emp_dialog_content(dialog), &(emp_button_desc_t){.text = "B"});
    lv_group_focus_obj(first);
    emp_check(lv_obj_add_event_cb(second, close_on_focus, LV_EVENT_FOCUSED, dialog) != NULL,
              "the button accepts a callback");
    press(LV_KEY_NEXT, 0);
    emp_check(open_dialogs() == 0U && emp_test_run(20) == EMP_OK, "a dialog can close when Tab moves the focus");
}

/* --- Dialogs above dialogs --- */

static bool open_second(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    app_t *app = user_data;
    (void)index;
    app->calls++;
    app->second = open_dialog(app->parent != NULL ? app->parent : dialog, "Second", NULL, app);
    return app->result;
}

static void check_nested(void)
{
    app_t app = {0};
    lv_obj_t *behind = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Behind"});
    press(LV_KEY_NEXT, 0);
    lv_obj_t *first = open_dialog(emp_test_screen(), "First", open_second, &app);
    lv_obj_t *first_button = find_component(panel_of(first), "OK");
    press(LV_KEY_NEXT, 0);
    press(LV_KEY_ENTER, 0);
    emp_check(open_dialogs() == 2U && lv_obj_has_state(first_button, LV_STATE_FOCUS_KEY) == false,
              "a dialog opens a second dialog, and the first one shows no focus");
    press(LV_KEY_NEXT, 0);
    emp_check(lv_obj_has_state(find_component(panel_of(app.second), "OK"), LV_STATE_FOCUS_KEY),
              "Tab moves the focus in the second dialog");
    press(LV_KEY_ESC, 0);
    emp_check(open_dialogs() == 1U && app.calls == 1U && lv_obj_has_state(first_button, LV_STATE_FOCUS_KEY),
              "Escape closes only the second dialog, and the focus returns to the first one");
    app.calls = 0;
    app.second = NULL;
    lv_obj_delete(first);
    emp_check(open_dialogs() == 0U && lv_obj_has_state(behind, LV_STATE_FOCUS_KEY), "the focus returns to the window");
    lv_obj_delete(behind);
}

static void check_replace(void)
{
    app_t app = {.result = true, .parent = emp_test_screen()};
    lv_obj_t *behind = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Behind"});
    press(LV_KEY_NEXT, 0);
    (void)open_dialog(emp_test_screen(), "First", open_second, &app);
    press(LV_KEY_NEXT, 0);
    press(LV_KEY_ENTER, 0);
    emp_check(open_dialogs() == 1U && emp_accessibility_role(app.second) == EMP_ROLE_DIALOG,
              "the first dialog closes below the second one");
    emp_check(!lv_obj_has_state(behind, LV_STATE_FOCUS_KEY), "the second dialog keeps the keyboard");
    press(LV_KEY_ESC, 0);
    emp_check(open_dialogs() == 0U && lv_obj_has_state(behind, LV_STATE_FOCUS_KEY),
              "the focus returns to the widget behind both dialogs");
    app.parent = NULL;
    lv_obj_t *first = open_dialog(emp_test_screen(), "First", open_second, &app);
    app.result = false;
    click_dialog_button(first, "OK");
    emp_check(open_dialogs() == 2U, "the second dialog belongs to the first one");
    lv_obj_delete(first);
    emp_check(open_dialogs() == 0U && lv_obj_has_state(behind, LV_STATE_FOCUSED),
              "the second dialog closes with the first one");
    lv_obj_delete(behind);
}

/* --- Windows --- */

static void check_two_windows(void)
{
    app_t app = {0};
    lv_obj_t *first = open_dialog(emp_test_screen(), "First window", NULL, &app);
    emp_window_t *window = open_window();
    lv_obj_t *second = open_dialog(emp_test_screen(), "Second window", NULL, &app);
    emp_check(lv_obj_get_display(second) != lv_obj_get_display(first) && lv_obj_get_width(second) == 400 &&
                  lv_obj_get_width(first) == 800,
              "each dialog is in the window of its parent");
    emp_check(emp_test_select_window(NULL) == EMP_OK && open_dialogs() == 1U, "the first window has one dialog");
    press(LV_KEY_ESC, 0);
    emp_check(open_dialogs() == 0U && emp_test_select_window(window) == EMP_OK && open_dialogs() == 1U,
              "Escape closes only the dialog of its window");
    click_dialog_button(second, "OK");
    emp_check(open_dialogs() == 0U, "the dialog of the second window gets the mouse");
    emp_check(emp_window_close(window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK, "the window closes");
}

/* Two dialogs are open. LVGL deletes the parent, the dialogs and the focus groups in its own order. */
static void open_two(app_t *app)
{
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Behind"});
    press(LV_KEY_NEXT, 0);
    (void)open_dialog(button, "First", act, app);
    lv_obj_t *second = open_dialog(emp_test_screen(), "Second", act, app);
    press(LV_KEY_NEXT, 0);
    emp_check(open_dialogs() == 2U && second != NULL, "two dialogs are open");
}

static void check_close(void)
{
    app_t app = {0};
    emp_window_t *window = open_window();
    open_two(&app);
    emp_check(emp_window_close(window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK && app.calls == 0U,
              "a window with two dialogs closes");
    open_two(&app);
    press(LV_KEY_ESC, 0);
    emp_check(app.calls == 1U, "the other window works");
}

/* --- Stop --- */

static bool stop_app(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    app_t *app = user_data;
    (void)index;
    app->calls++;
    emp_check(emp_stop() == EMP_OK && emp_accessibility_role(dialog) == EMP_ROLE_DIALOG,
              "the callback stops the app, and the dialog is still valid");
    return app->result;
}

static void check_stop(input_t input, bool result)
{
    app_t app = {.result = result};
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts again");
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Behind"});
    press(LV_KEY_NEXT, 0);
    (void)open_dialog(button, "First", NULL, &app);
    lv_obj_t *second = open_dialog(emp_test_screen(), "Second", stop_app, &app);
    select_with(second, input);
    emp_check(app.calls == 1U, "the callback runs one time");
    emp_check(emp_test_stop() == EMP_ERROR_NOT_STARTED, "the app stopped after the callback");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    for (int action = 0; action < ACTION_COUNT; action++) {
        for (int input = 0; input < INPUT_COUNT; input++) {
            check_action((action_t)action, (input_t)input, true);
            check_action((action_t)action, (input_t)input, false);
        }
    }
    check_parent();
    check_parent_in_event();
    find_callback_size();
    check_parent_without_memory(false);
    check_parent_without_memory(true);
    check_focus_callback();
    check_nested();
    check_replace();
    check_two_windows();
    check_close();
    app_t app = {0};
    lv_obj_clean(emp_test_screen());
    open_two(&app);
    emp_check(emp_test_stop() == EMP_OK, "the app stops while two dialogs are open");
    for (int input = 0; input < INPUT_COUNT; input++) {
        check_stop((input_t)input, true);
        check_stop((input_t)input, false);
    }
    return emp_check_exit_code();
}
