/* A dialog replaces the focus group of its window. The test acts as the dialog: it uses only the groups. */

#include <emp_internal/input.h>
#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stddef.h>

/* Two buttons in one group */
typedef struct part {
    lv_display_t *display;
    lv_group_t *group;
    lv_group_t *below; /* the group that returns when the dialog closes */
    lv_obj_t *box;
    lv_obj_t *buttons[2];
    unsigned int inputs; /* keys, presses and clicks of the two buttons */
} part_t;

static void count_input(lv_event_t *event)
{
    part_t *part = lv_event_get_user_data(event);
    part->inputs++;
}

static void add_buttons(part_t *part, lv_obj_t *parent)
{
    part->box = lv_obj_create(parent);
    lv_obj_remove_style_all(part->box);
    lv_obj_set_size(part->box, 200, 100);
    for (int i = 0; i < 2; i++) {
        lv_obj_t *button = lv_button_create(part->box);
        lv_obj_set_pos(button, 0, i * 40);
        lv_obj_set_size(button, 100, 30);
        lv_group_add_obj(part->group, button);
        emp_check(lv_obj_add_event_cb(button, count_input, LV_EVENT_KEY, part) != NULL &&
                      lv_obj_add_event_cb(button, count_input, LV_EVENT_PRESSED, part) != NULL &&
                      lv_obj_add_event_cb(button, count_input, LV_EVENT_RELEASED, part) != NULL &&
                      lv_obj_add_event_cb(button, count_input, LV_EVENT_CLICKED, part) != NULL,
                  "the button accepts callbacks");
        part->buttons[i] = button;
    }
}

static void open_window(part_t *part, emp_window_t **window)
{
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 200}, window) == EMP_OK &&
                  emp_test_select_window(*window) == EMP_OK,
              "a window opens");
    lv_obj_t *screen = emp_window_screen(*window);
    *part = (part_t){.display = lv_obj_get_display(screen), .group = emp_window_focus_group(*window)};
    add_buttons(part, screen);
}

static void close_window(emp_window_t *window)
{
    emp_check(emp_window_close(window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK, "the window closes");
}

static void open_dialog(part_t *dialog, lv_display_t *display)
{
    *dialog = (part_t){
        .display = display,
        .group = emp_focus_group_create(display),
        .below = emp_display_focus_group(display),
    };
    emp_check(dialog->group != NULL && emp_display_set_focus_group(display, dialog->group) == EMP_OK,
              "a dialog replaces the focus group");
    add_buttons(dialog, lv_display_get_layer_top(display));
}

/* The callbacks for the focus can call it again. */
static void close_dialog(part_t *dialog)
{
    lv_group_t *group = dialog->group;
    if (group == NULL) {
        return;
    }
    dialog->group = NULL;
    if (emp_display_focus_group(dialog->display) == group) {
        emp_check(emp_display_set_focus_group(dialog->display, dialog->below) == EMP_OK, "the old group returns");
    }
    emp_focus_group_delete(group);
    lv_obj_delete(dialog->box);
}

static void press(uint32_t key)
{
    emp_check(emp_test_key(key, 0) == EMP_OK, "the user presses a key");
}

static bool has_focus(const lv_obj_t *widget)
{
    return lv_obj_has_state(widget, LV_STATE_FOCUSED);
}

static bool has_ring(const lv_obj_t *widget)
{
    return has_focus(widget) && lv_obj_has_state(widget, LV_STATE_FOCUS_KEY);
}

static bool has_no_focus(const part_t *part)
{
    return !has_focus(part->buttons[0]) && !has_focus(part->buttons[1]);
}

/* --- Rules --- */

static void check_dialog(void)
{
    emp_window_t *window = NULL;
    part_t ui;
    part_t dialog;
    open_window(&ui, &window);
    press(LV_KEY_NEXT);
    press(LV_KEY_NEXT);
    emp_check(has_ring(ui.buttons[1]), "the user selects a button");

    open_dialog(&dialog, ui.display);
    emp_check(emp_window_focus_group(window) == dialog.group, "the window uses the group of the dialog");
    emp_check(has_no_focus(&ui) && has_no_focus(&dialog), "a new dialog has no focus, and no ring shows behind it");
    ui.inputs = 0;
    press(LV_KEY_ENTER);
    emp_check(emp_test_text(" ") == EMP_OK && ui.inputs == 0U && dialog.inputs == 0U, "Enter and Space do nothing");
    press(LV_KEY_NEXT);
    emp_check(has_ring(dialog.buttons[0]), "the first Tab goes to the first widget of the dialog");
    press(LV_KEY_PREV);
    emp_check(has_ring(dialog.buttons[1]) && has_no_focus(&ui), "the focus stays in the dialog");
    lv_obj_set_hidden(dialog.buttons[1], true);
    emp_check(has_no_focus(&dialog), "a hidden widget of the dialog loses the focus");

    close_dialog(&dialog);
    emp_check(has_ring(ui.buttons[1]) && !has_focus(ui.buttons[0]), "the focus and its ring return");
    press(LV_KEY_ENTER);
    emp_check(ui.inputs > 0U, "the widget gets the keys again");

    emp_check(emp_test_click(ui.buttons[0]) == EMP_OK, "the user clicks a button");
    open_dialog(&dialog, ui.display);
    press(LV_KEY_NEXT);
    close_dialog(&dialog);
    emp_check(has_focus(ui.buttons[0]) && !has_ring(ui.buttons[0]), "a focus without a ring returns without a ring");
    close_window(window);
}

/* The widget behind the dialog changes while the dialog is open. */
static void check_changed_behind(void)
{
    enum { DELETE, HIDE, HIDE_PARENT, DISABLE, CHANGE_COUNT };
    for (int change = 0; change < CHANGE_COUNT; change++) {
        emp_window_t *window = NULL;
        part_t ui;
        part_t dialog;
        open_window(&ui, &window);
        press(LV_KEY_NEXT);
        open_dialog(&dialog, ui.display);
        lv_obj_t *button = ui.buttons[0];
        if (change == DELETE) {
            lv_obj_delete(button);
        } else if (change == DISABLE) {
            lv_obj_add_state(button, LV_STATE_DISABLED);
        } else {
            lv_obj_set_hidden(change == HIDE ? button : ui.box, true);
        }
        close_dialog(&dialog);
        ui.inputs = 0;
        press(LV_KEY_ENTER);
        emp_check(emp_test_text(" ") == EMP_OK && ui.inputs == 0U, "no widget gets a key");
        emp_check(!has_focus(ui.buttons[1]), "no other widget gets the focus");
        emp_check(change == DELETE || has_focus(button) == (change == DISABLE), "only a disabled widget keeps the focus");
        lv_obj_set_hidden(ui.box, false);
        press(LV_KEY_NEXT);
        emp_check(has_ring(ui.buttons[1]), "Tab continues at the place of the widget");
        close_window(window);
    }
}

static void check_two_dialogs(void)
{
    emp_window_t *window = NULL;
    part_t ui;
    part_t lower;
    part_t upper;
    open_window(&ui, &window);
    press(LV_KEY_NEXT);
    open_dialog(&lower, ui.display);
    press(LV_KEY_NEXT);
    open_dialog(&upper, ui.display);
    press(LV_KEY_PREV);
    emp_check(has_ring(upper.buttons[1]) && has_no_focus(&lower) && has_no_focus(&ui), "only the upper dialog has the focus");
    close_dialog(&upper);
    emp_check(has_ring(lower.buttons[0]) && has_no_focus(&ui), "the focus returns to the lower dialog");

    open_dialog(&upper, ui.display);
    press(LV_KEY_PREV);
    close_dialog(&lower);
    emp_check(has_ring(upper.buttons[1]) && has_no_focus(&ui), "the lower dialog closes first, and the focus stays");
    emp_check(emp_display_set_focus_group(ui.display, upper.below) == EMP_ERROR_INVALID_ARGUMENT &&
                  has_ring(upper.buttons[1]),
              "a deleted group cannot return");
    upper.below = ui.group;
    close_dialog(&upper);
    emp_check(has_ring(ui.buttons[0]), "the focus returns to the window");
    close_window(window);
}

static void check_errors(void)
{
    emp_window_t *window = NULL;
    part_t ui;
    part_t dialog;
    open_window(&ui, &window);
    press(LV_KEY_NEXT);
    lv_group_t *plain = lv_group_create();
    emp_check(emp_display_set_focus_group(ui.display, plain) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_display_set_focus_group(ui.display, NULL) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_display_focus_group(ui.display) == ui.group,
              "a group without the focus rules is an error");
    lv_group_delete(plain);
    emp_check(emp_focus_group_create(NULL) == NULL, "a group needs a display");
    emp_check(emp_display_set_focus_group(ui.display, ui.group) == EMP_OK && has_ring(ui.buttons[0]),
              "the active group can be set again");

    open_dialog(&dialog, ui.display);
    press(LV_KEY_NEXT);
    emp_focus_group_delete(dialog.group);
    emp_check(emp_display_focus_group(ui.display) == ui.group && has_ring(ui.buttons[0]) && has_no_focus(&dialog),
              "after the delete of the active group, the window uses its own group");
    emp_focus_group_delete(dialog.group);
    emp_focus_group_delete(NULL);
    emp_check(emp_test_run(20) == EMP_OK && lv_obj_get_group(dialog.buttons[0]) == NULL, "the widgets have no group");
    close_window(window);
}

/* --- A callback for the focus closes the dialog --- */

static void close_dialog_in_callback(lv_event_t *event)
{
    close_dialog(lv_event_get_user_data(event));
}

static void delete_group_in_callback(lv_event_t *event)
{
    const part_t *dialog = lv_event_get_user_data(event);
    emp_focus_group_delete(dialog->group);
}

/* The outer event of LVGL still reads the group. The input is the mouse wheel, because LVGL cannot read a mouse or a key
 * while it handles a different one. */
static void delete_group_and_send_input(lv_event_t *event)
{
    delete_group_in_callback(event);
    emp_check(emp_test_mouse_wheel(1) == EMP_OK, "the callback sends input");
}

static void close_window_in_callback(lv_event_t *event)
{
    emp_check(emp_window_close(lv_event_get_user_data(event)) == EMP_OK, "the callback closes the window");
}

static void check_close_in_callback(lv_event_code_t code, lv_event_cb_t callback)
{
    emp_window_t *window = NULL;
    part_t ui;
    part_t dialog;
    open_window(&ui, &window);
    press(LV_KEY_NEXT);
    open_dialog(&dialog, ui.display);
    if (code != LV_EVENT_FOCUSED) {
        press(LV_KEY_NEXT);
    }
    emp_check(lv_obj_add_event_cb(dialog.buttons[0], callback, code, &dialog) != NULL, "the button accepts a callback");
    ui.inputs = 0;
    press(code == LV_EVENT_KEY || code == LV_EVENT_PRESSED ? LV_KEY_ENTER : LV_KEY_NEXT);
    emp_check(emp_display_focus_group(ui.display) == ui.group && has_ring(ui.buttons[0]) && !has_focus(ui.buttons[1]),
              "the focus returns to the widget behind the dialog");
    emp_check(ui.inputs == 0U, "the release of the key goes to no widget");
    press(LV_KEY_NEXT);
    emp_check(emp_test_run(20) == EMP_OK && has_ring(ui.buttons[1]), "the keyboard still works");
    close_window(window);
}

static void check_close_window_in_callback(void)
{
    emp_window_t *window = NULL;
    part_t ui;
    part_t dialog;
    open_window(&ui, &window);
    open_dialog(&dialog, ui.display);
    emp_check(lv_obj_add_event_cb(dialog.buttons[0], close_window_in_callback, LV_EVENT_FOCUSED, window) != NULL,
              "the button accepts a callback");
    /* emp_test_key also sends the release, but the window does not exist then. */
    emp_check(emp_window_input(window, &(emp_input_t){.kind = EMP_INPUT_KEY, .key = LV_KEY_NEXT, .pressed = true}) == EMP_OK,
              "the user presses Tab");
    emp_check(emp_window_screen(window) == NULL && emp_test_select_window(NULL) == EMP_OK, "the window closes");
    emp_focus_group_delete(dialog.group); /* The dialog has no window any more. */
}

/* A dialog deletes its group when LVGL deletes its widgets. */
static void delete_group_with_box(lv_event_t *event)
{
    emp_focus_group_delete(lv_event_get_user_data(event));
}

static void check_close_window_with_dialog(void)
{
    emp_window_t *window = NULL;
    part_t ui;
    part_t dialog;
    open_window(&ui, &window);
    open_dialog(&dialog, ui.display);
    emp_check(lv_obj_add_event_cb(dialog.box, delete_group_with_box, LV_EVENT_DELETE, dialog.group) != NULL,
              "the dialog accepts a callback");
    press(LV_KEY_NEXT);
    close_window(window);
}

/* The app stops after the callback, but before the next frame. */
static void check_stop(void)
{
    emp_window_t *window = NULL;
    part_t ui;
    part_t dialog;
    open_window(&ui, &window);
    open_dialog(&dialog, ui.display);
    emp_check(lv_obj_add_event_cb(dialog.buttons[0], close_dialog_in_callback, LV_EVENT_FOCUSED, &dialog) != NULL,
              "the button accepts a callback");
    lv_group_focus_next(dialog.group); /* Not in an event of the platform module, thus nothing releases the group. */
    emp_check(dialog.group == NULL, "the callback closes the dialog");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_dialog();
    check_changed_behind();
    check_two_dialogs();
    check_errors();
    static const lv_event_code_t codes[] = {LV_EVENT_FOCUSED, LV_EVENT_DEFOCUSED, LV_EVENT_KEY, LV_EVENT_PRESSED};
    for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) {
        check_close_in_callback(codes[i], close_dialog_in_callback);
        check_close_in_callback(codes[i], delete_group_in_callback);
        check_close_in_callback(codes[i], delete_group_and_send_input);
    }
    check_close_window_in_callback();
    check_close_window_with_dialog();
    check_stop();
    emp_check(emp_test_start(NULL) == EMP_OK, "the app starts again");
    check_dialog();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
