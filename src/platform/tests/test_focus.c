/* The keyboard focus of a window starts and moves as in a web browser. The widgets are plain LVGL buttons that the app adds
 * to the focus group of the window. */

#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stddef.h>
#include <string.h>

enum { BUTTON_COUNT = 4 };

typedef struct ui {
    emp_window_t *window;
    lv_obj_t *box; /* the parent of the buttons */
    lv_obj_t *buttons[BUTTON_COUNT];
    unsigned int inputs[BUTTON_COUNT]; /* keys, presses and clicks */
} ui_t;

static void count_input(lv_event_t *event)
{
    unsigned int *inputs = lv_event_get_user_data(event);
    (*inputs)++;
}

static void add_button(ui_t *ui, int index)
{
    lv_obj_t *button = lv_button_create(ui->box);
    lv_obj_set_pos(button, 0, index * 30);
    lv_obj_set_size(button, 60, 20);
    lv_group_add_obj(emp_window_focus_group(ui->window), button);
    emp_check(lv_obj_get_group(button) == emp_window_focus_group(ui->window), "the app adds a plain LVGL button");
    static const lv_event_code_t inputs[] = {LV_EVENT_KEY, LV_EVENT_PRESSED, LV_EVENT_CLICKED};
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        emp_check(lv_obj_add_event_cb(button, count_input, inputs[i], &ui->inputs[index]) != NULL,
                  "the button accepts a callback");
    }
    ui->buttons[index] = button;
}

/* Opens a new window with four buttons. */
static void open_ui(ui_t *ui)
{
    *ui = (ui_t){0};
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 200}, &ui->window) == EMP_OK &&
                  emp_test_select_window(ui->window) == EMP_OK,
              "a window opens");
    ui->box = lv_obj_create(emp_window_screen(ui->window));
    lv_obj_remove_style_all(ui->box);
    lv_obj_set_size(ui->box, 200, 200);
    for (int i = 0; i < BUTTON_COUNT; i++) {
        add_button(ui, i);
    }
    emp_check(emp_test_run(20) == EMP_OK, "the window shows the buttons");
}

static void close_ui(const ui_t *ui)
{
    emp_check(emp_window_close(ui->window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK, "the window closes");
}

/* --- The user --- */

static void tab(void)
{
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK, "the user presses Tab");
}

static void back_tab(void)
{
    emp_check(emp_test_key(LV_KEY_NEXT, EMP_MODIFIER_SHIFT) == EMP_OK, "the user presses Shift+Tab");
}

/* Returns the number of the only button with a focus ring, or -1 if no button has one. */
static int ring(const ui_t *ui)
{
    int found = -1;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (ui->buttons[i] != NULL && lv_obj_has_state(ui->buttons[i], LV_STATE_FOCUS_KEY)) {
            emp_check(found == -1, "only one button shows the focus ring");
            found = i;
        }
    }
    return found;
}

/* As ring, but for the focus with and without a ring. */
static int focus(const ui_t *ui)
{
    int found = -1;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (ui->buttons[i] != NULL && lv_obj_has_state(ui->buttons[i], LV_STATE_FOCUSED)) {
            emp_check(found == -1, "only one button has the focus");
            found = i;
        }
    }
    return found;
}

/* Returns true if no button gets a key, a press or a click. */
static bool keys_do_nothing(ui_t *ui)
{
    (void)memset(ui->inputs, 0, sizeof(ui->inputs));
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && emp_test_text(" ") == EMP_OK &&
                  emp_test_key(LV_KEY_DOWN, 0) == EMP_OK && emp_test_key(LV_KEY_ESC, 0) == EMP_OK,
              "the user presses Enter, Space, Down and Escape");
    unsigned int sum = 0;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        sum += ui->inputs[i];
    }
    return sum == 0U;
}

/* --- Start --- */

static void check_start(void)
{
    ui_t ui;
    open_ui(&ui);
    emp_check(focus(&ui) == -1 && ring(&ui) == -1, "in a new window, no button has the focus");
    emp_check(keys_do_nothing(&ui), "in a new window, the keys do nothing");
    tab();
    emp_check(ring(&ui) == 0, "the first Tab shows the ring on the first button");
    emp_check(!keys_do_nothing(&ui) && ui.inputs[0] > 0U, "the button with the ring gets the keys");
    back_tab();
    emp_check(ring(&ui) == 3, "Shift+Tab on the first button goes to the last button");
    tab();
    emp_check(ring(&ui) == 0, "Tab on the last button goes to the first button");
    close_ui(&ui);

    open_ui(&ui);
    back_tab();
    emp_check(ring(&ui) == 3, "the first Shift+Tab shows the ring on the last button");
    close_ui(&ui);
}

static void check_empty_window(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_OK && emp_test_select_window(window) == EMP_OK, "a window opens");
    lv_group_t *group = emp_window_focus_group(window);
    emp_check(group != NULL && group != emp_window_focus_group(NULL), "a window has its own focus group");
    tab();
    back_tab();
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && emp_test_text(" ") == EMP_OK,
              "keys in a window without widgets have no effect");
    emp_check(emp_window_close(window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK, "the window closes");
    emp_check(emp_window_focus_group(window) == NULL && emp_window_focus_group(NULL) == NULL,
              "a closed window has no focus group");
}

static void check_continue(void)
{
    ui_t ui;
    open_ui(&ui);
    emp_check(emp_test_click(ui.buttons[1]) == EMP_OK && focus(&ui) == 1 && ring(&ui) == -1,
              "a click gives the focus to the button without a ring");
    tab();
    emp_check(ring(&ui) == 2 && focus(&ui) == 2, "Tab continues after the clicked button");
    close_ui(&ui);

    open_ui(&ui);
    lv_group_focus_obj(ui.buttons[2]);
    emp_check(focus(&ui) == 2 && !keys_do_nothing(&ui) && ui.inputs[2] > 0U, "the app gives the focus to a button");
    back_tab();
    emp_check(ring(&ui) == 1 && focus(&ui) == 1, "Shift+Tab continues before the button of the app");
    close_ui(&ui);
}

/* --- The button with the focus goes away --- */

typedef enum way {
    DELETE_BUTTON,
    HIDE_BUTTON,
    WAY_COUNT
} way_t;

static void take_away(ui_t *ui, way_t way, int index)
{
    if (way == DELETE_BUTTON) {
        lv_obj_delete(ui->buttons[index]);
        ui->buttons[index] = NULL;
    } else {
        lv_obj_set_hidden(ui->buttons[index], true);
    }
}

static void check_gone(way_t way, bool with_ring)
{
    ui_t ui;
    for (int back = 0; back < 2; back++) {
        open_ui(&ui);
        if (with_ring) {
            tab();
            tab();
        } else {
            emp_check(emp_test_click(ui.buttons[1]) == EMP_OK, "the user clicks the second button");
        }
        take_away(&ui, way, 1);
        emp_check(focus(&ui) == -1 && ring(&ui) == -1, "no other button gets the focus");
        emp_check(keys_do_nothing(&ui), "the keys then do nothing");
        if (back == 0) {
            tab();
        } else {
            back_tab();
        }
        emp_check(ring(&ui) == (back == 0 ? 2 : 0), "the keyboard continues at the place of the button");
        close_ui(&ui);
    }
}

static void check_shown_again(void)
{
    ui_t ui;
    open_ui(&ui);
    lv_group_focus_obj(ui.buttons[1]);
    take_away(&ui, HIDE_BUTTON, 1);
    tab();
    lv_obj_set_hidden(ui.buttons[1], false);
    back_tab();
    emp_check(ring(&ui) == 1, "a button that the app shows again has its old place in the order");
    back_tab();
    emp_check(ring(&ui) == 0, "the other buttons keep their places");
    back_tab();
    emp_check(ring(&ui) == 3, "the order has no other places");

    take_away(&ui, HIDE_BUTTON, 3);
    take_away(&ui, DELETE_BUTTON, 3);
    emp_check(keys_do_nothing(&ui), "the app can delete a hidden button");
    back_tab();
    emp_check(ring(&ui) == 2, "the place stays after the delete");

    take_away(&ui, HIDE_BUTTON, 2);
    lv_group_focus_obj(ui.buttons[0]);
    emp_check(focus(&ui) == 0, "after a button is hidden, the app can select the next one");
    close_ui(&ui);
}

/* The app deletes a part of the UI, or all of it. */
static void check_many_gone(void)
{
    ui_t ui;
    open_ui(&ui);
    tab();
    tab();
    take_away(&ui, DELETE_BUTTON, 1);
    take_away(&ui, DELETE_BUTTON, 2);
    take_away(&ui, HIDE_BUTTON, 0);
    tab();
    emp_check(ring(&ui) == 3, "Tab goes to the only button");
    take_away(&ui, HIDE_BUTTON, 3);
    emp_check(keys_do_nothing(&ui), "without a visible button, the keys do nothing");
    tab();
    back_tab();
    emp_check(ring(&ui) == -1, "Tab does not go to a hidden button");
    lv_obj_set_hidden(ui.buttons[0], false);
    tab();
    emp_check(ring(&ui) == 0, "Tab finds a button that the app shows again");

    lv_obj_clean(ui.box);
    (void)memset(ui.buttons, 0, sizeof(ui.buttons));
    for (int i = 0; i < BUTTON_COUNT; i++) {
        add_button(&ui, i);
    }
    emp_check(focus(&ui) == -1 && keys_do_nothing(&ui), "a new UI starts without a focus");
    tab();
    emp_check(ring(&ui) == 0, "in a new UI, the first Tab goes to the first button");
    close_ui(&ui);
}

static void check_hidden_parent(void)
{
    ui_t ui;
    open_ui(&ui);
    tab();
    lv_obj_set_hidden(ui.box, true);
    emp_check(keys_do_nothing(&ui), "a button in a hidden parent gets no key");
    tab();
    emp_check(focus(&ui) == -1, "Tab does not go into a hidden parent");
    lv_obj_set_hidden(ui.box, false);
    tab();
    emp_check(ring(&ui) == 1, "the keyboard continues when the app shows the parent again");
    close_ui(&ui);
}

static void check_disabled(void)
{
    ui_t ui;
    open_ui(&ui);
    tab();
    tab();
    lv_obj_add_state(ui.buttons[1], LV_STATE_DISABLED);
    emp_check(keys_do_nothing(&ui), "a disabled button gets no key");
    lv_obj_remove_state(ui.buttons[1], LV_STATE_DISABLED);
    emp_check(!keys_do_nothing(&ui) && ui.inputs[1] > 0U, "a button that the app enables again gets the keys");
    lv_obj_add_state(ui.buttons[1], LV_STATE_DISABLED);
    tab();
    emp_check(ring(&ui) == 2, "Tab continues after the disabled button");
    back_tab();
    emp_check(ring(&ui) == 0, "Shift+Tab does not go to the disabled button");
    close_ui(&ui);
}

/* --- Screens and windows --- */

static void check_screens(void)
{
    ui_t ui;
    open_ui(&ui);
    lv_obj_t *first_screen = emp_window_screen(ui.window);
    emp_check(lv_obj_get_child_count(first_screen) == 1U, "the screen has only the widgets of the app");
    tab();
    lv_display_t *test_display = lv_display_get_default();
    lv_display_set_default(lv_obj_get_display(first_screen)); /* LVGL makes a screen on the default display. */
    lv_obj_t *second_screen = lv_obj_create(NULL);
    lv_display_set_default(test_display);
    lv_screen_load(second_screen);
    emp_check(keys_do_nothing(&ui), "a button on a different screen gets no key");
    lv_obj_t *button = lv_button_create(second_screen);
    lv_group_add_obj(emp_window_focus_group(ui.window), button);
    tab();
    emp_check(focus(&ui) == -1 && lv_obj_has_state(button, LV_STATE_FOCUS_KEY),
              "Tab goes only to widgets of the active screen");
    tab();
    emp_check(focus(&ui) == -1, "Tab does not go back to the first screen");
    lv_screen_load(first_screen);
    lv_obj_delete(second_screen);
    emp_check(keys_do_nothing(&ui), "the app can delete the screen that had the focus");
    tab();
    emp_check(ring(&ui) == 0, "Tab goes to the first button again");

    lv_obj_clean(first_screen);
    (void)memset(ui.buttons, 0, sizeof(ui.buttons));
    emp_check(lv_obj_get_child_count(first_screen) == 0U && keys_do_nothing(&ui), "the app removes all widgets");
    ui.box = first_screen;
    add_button(&ui, 0);
    emp_check(keys_do_nothing(&ui), "the first new button does not get the focus");
    tab();
    emp_check(ring(&ui) == 0, "the focus works after lv_obj_clean");
    close_ui(&ui);
}

static void check_windows(void)
{
    ui_t first;
    ui_t second;
    open_ui(&first);
    tab();
    open_ui(&second);
    emp_check(ring(&first) == 0 && focus(&second) == -1, "a new window does not change the focus of the first window");
    tab();
    tab();
    emp_check(ring(&first) == 0 && ring(&second) == 1, "each window has its own focus");
    take_away(&second, HIDE_BUTTON, 1);
    emp_check(emp_test_click(second.buttons[3]) == EMP_OK && ring(&first) == 0 && focus(&second) == 3,
              "a click changes only the focus of its window");
    emp_check(emp_test_select_window(first.window) == EMP_OK, "the user goes to the first window");
    tab();
    emp_check(ring(&first) == 1 && focus(&second) == 3, "Tab changes only the focus of its window");
    close_ui(&second);
    emp_check(emp_test_select_window(first.window) == EMP_OK, "the user goes to the first window");
    tab();
    emp_check(ring(&first) == 2, "the first window keeps its focus when the second one closes");
    close_ui(&first);
}

/* --- Callbacks --- */

static void delete_target(lv_event_t *event)
{
    lv_obj_delete(lv_event_get_current_target_obj(event));
}

static void check_delete_in_callback(lv_event_code_t code)
{
    ui_t ui;
    open_ui(&ui);
    tab();
    emp_check(lv_obj_add_event_cb(ui.buttons[1], delete_target, code, NULL) != NULL, "the button accepts a callback");
    tab();
    if (code == LV_EVENT_DEFOCUSED) {
        lv_group_focus_obj(ui.buttons[2]);
        ui.buttons[1] = NULL;
        lv_group_focus_obj(ui.buttons[2]);
        emp_check(focus(&ui) == 2, "the callback deletes the button that loses the focus");
    } else {
        if (code == LV_EVENT_CLICKED) {
            emp_check(ring(&ui) == 1 && emp_test_key(LV_KEY_ENTER, 0) == EMP_OK, "the user presses Enter");
        }
        ui.buttons[1] = NULL;
        emp_check(focus(&ui) == -1 || code == LV_EVENT_FOCUSED, "no other button gets the focus");
        emp_check(emp_test_run(20) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && ring(&ui) >= 0,
                  "the keyboard still works");
    }
    close_ui(&ui);
}

/* A widget takes the focus and goes away in one event. */
static void focus_and_delete(lv_event_t *event)
{
    lv_obj_t *button = lv_event_get_current_target_obj(event);
    lv_group_focus_obj(button);
    lv_obj_delete(button);
}

static void check_focus_and_delete(void)
{
    ui_t ui;
    open_ui(&ui);
    lv_obj_set_click_focusable(ui.buttons[2], false);
    emp_check(lv_obj_add_event_cb(ui.buttons[2], focus_and_delete, LV_EVENT_CLICKED, NULL) != NULL &&
                  emp_test_click(ui.buttons[2]) == EMP_OK,
              "the user clicks a button that takes the focus and goes away");
    ui.buttons[2] = NULL;
    tab();
    emp_check(ring(&ui) >= 0, "the keyboard still works");
    close_ui(&ui);
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_start();
    check_empty_window();
    check_continue();
    for (int way = 0; way < WAY_COUNT; way++) {
        check_gone((way_t)way, false);
        check_gone((way_t)way, true);
    }
    check_shown_again();
    check_many_gone();
    check_hidden_parent();
    check_disabled();
    check_screens();
    check_windows();
    check_delete_in_callback(LV_EVENT_FOCUSED);
    check_delete_in_callback(LV_EVENT_CLICKED);
    check_delete_in_callback(LV_EVENT_DEFOCUSED);
    check_focus_and_delete();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
