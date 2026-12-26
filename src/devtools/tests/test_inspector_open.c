/* The key of the inspector, the selection of a widget, more than one window, start and stop. */

#include "inspector_view.h"

#include <emp_internal/input.h>
#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

enum { WIDTH = 800, HEIGHT = 400 };

static lv_obj_t *add_box(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, width, height);
    return box;
}

static void click(float x, float y)
{
    emp_check(emp_test_mouse_move(x, y) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && emp_test_run(0) == EMP_OK,
              "the user clicks");
}

static void press_key(uint32_t key)
{
    emp_check(emp_test_key(key, 0) == EMP_OK && emp_test_run(0) == EMP_OK, "the user presses a key");
}

static void check_key(void)
{
    lv_obj_t *screen = emp_test_screen();
    press_key(EMP_KEY_F12);
    emp_check(!view_is_open(screen), "the key has no effect before the start of the inspector");
    emp_check(emp_inspector_start(0) == EMP_OK && emp_test_run(0) == EMP_OK && !view_is_open(screen),
              "the inspector is closed after its start");
    press_key(EMP_KEY_F12);
    emp_check(view_is_open(screen) && view_has(screen, "Click a widget"), "the key opens the inspector");
    press_key(EMP_KEY_F1);
    emp_check(view_is_open(screen), "a different key does not close it");
    press_key(EMP_KEY_F12);
    emp_check(!view_is_open(screen), "the same key closes it");

    emp_check(emp_inspector_start(LV_KEY_ESC) == EMP_OK, "the app selects a different key");
    press_key(EMP_KEY_F12);
    emp_check(!view_is_open(screen), "the old key has no effect");
    press_key(LV_KEY_ESC);
    emp_check(view_is_open(screen), "the new key opens the inspector");
    emp_check(emp_inspector_stop() == EMP_OK && !view_is_open(screen), "the stop closes the inspector");
    press_key(LV_KEY_ESC);
    emp_check(!view_is_open(screen), "the key has no effect after the stop");
    emp_check(emp_inspector_stop() == EMP_OK, "a second stop has no effect");
}

static void check_selection(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_t *outer = add_box(screen, 20, 20, 200, 100);
    lv_obj_t *inner = add_box(outer, 10, 10, 60, 40);
    lv_obj_set_clickable(inner, false);
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
    press_key(EMP_KEY_F12);
    click(40, 40);
    emp_check(view_has(screen, "lv_obj, 60 x 40 px at 30, 30"), "a click also selects a widget that is not clickable");
    click(40, 40);
    emp_check(view_has(screen, "200 x 100 px at 20, 20"), "one more click selects the parent");
    click(40, 40);
    emp_check(view_has(screen, "800 x 400 px at 0, 0"), "the last parent is the screen");
    click(40, 40);
    emp_check(view_has(screen, "60 x 40 px"), "after the screen, the selection starts again");
    click(150, 100);
    emp_check(view_has(screen, "200 x 100 px"), "a click on a different place selects the widget there");
    emp_check(emp_test_touch(1, true, 40, 40) == EMP_OK && emp_test_touch(1, false, 40, 40) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && view_has(screen, "60 x 40 px"),
              "a finger selects a widget");

    lv_obj_set_width(inner, 80);
    emp_check(emp_test_run(0) == EMP_OK && view_has(screen, "80 x 40 px"), "the panel follows a new size");
    lv_obj_delete(inner);
    (void)add_box(outer, 10, 10, 50, 50); /* It can get the address of the deleted widget. */
    emp_check(emp_test_run(0) == EMP_OK && view_has(screen, "Click a widget"),
              "the app can delete the selected widget");
    lv_obj_set_hidden(outer, true);
    click(150, 100);
    emp_check(view_has(screen, "800 x 400 px"), "a click does not select a hidden widget");
    click((float)WIDTH - 10.0f, 10);
    emp_check(view_has(screen, "800 x 400 px"), "a click on the panel selects nothing");
    lv_obj_clean(screen);
    emp_check(emp_inspector_stop() == EMP_OK, "the inspector stops");
}

/* The text of a button is a child of the button, but the developer means the button. */
static void check_text_of_button(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_t *button = add_box(screen, 20, 20, 200, 100);
    lv_group_add_obj(emp_display_focus_group(lv_obj_get_display(button)), button);
    lv_label_set_text_static(lv_label_create(button), "Save");
    lv_obj_t *box = add_box(screen, 20, 200, 200, 100);
    lv_label_set_text_static(lv_label_create(box), "Text");
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
    press_key(EMP_KEY_F12);
    click(25, 25);
    emp_check(view_has(screen, "200 x 100 px at 20, 20"), "a click on the text of a button selects the button");
    click(25, 25);
    emp_check(view_has(screen, "800 x 400 px at 0, 0"), "one more click selects the parent of the button");
    click(25, 25);
    emp_check(view_has(screen, "lv_label"), "after the screen, the text itself is selected");
    click(25, 25);
    emp_check(view_has(screen, "200 x 100 px at 20, 20"), "the parent of the text is the button");
    click(25, 205);
    emp_check(view_has(screen, "lv_label"), "a text in a widget that the keyboard cannot reach is selected itself");
    lv_obj_clean(screen);
    emp_check(emp_inspector_stop() == EMP_OK, "the inspector stops");
}

/* A dialog is on the top layer of the display. */
static void check_dialog(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_t *layer = lv_display_get_layer_top(lv_obj_get_display(screen));
    lv_obj_t *cover = add_box(layer, 0, 0, WIDTH, HEIGHT);
    (void)add_box(cover, 40, 40, 90, 30);
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
    press_key(EMP_KEY_F12);
    click(50, 50);
    emp_check(view_has(screen, "90 x 30 px at 40, 40"), "a click selects a widget in a dialog");
    click(50, 50);
    emp_check(view_has(screen, "800 x 400 px at 0, 0"), "the parent is the cover of the dialog");
    click(50, 50);
    emp_check(view_has(screen, "90 x 30 px"), "the layer itself is not a widget of the app");
    lv_obj_delete(cover);
    emp_check(emp_test_run(0) == EMP_OK && view_has(screen, "Click a widget"), "the app closes the dialog");
    emp_check(emp_inspector_stop() == EMP_OK, "the inspector stops");
}

static void check_windows(void)
{
    lv_obj_t *first = emp_test_screen();
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a second window opens");
    lv_obj_t *second = emp_window_screen(window);
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
    press_key(EMP_KEY_F12);
    emp_check(view_is_open(first) && !view_is_open(second), "the inspector opens in the window that gets the key");

    emp_check(emp_test_select_window(window) == EMP_OK, "the user goes to the second window");
    press_key(EMP_KEY_F12);
    emp_check(!view_is_open(first) && view_is_open(second), "the key moves the inspector to the second window");
    click(100, 100);
    emp_check(view_has(second, "800 x 600 px"), "a click selects a widget of the second window");
    emp_check(emp_window_close(window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK &&
                  emp_test_run(100) == EMP_OK,
              "the window with the inspector closes");
    emp_check(!view_is_open(first), "the inspector is closed");
    press_key(EMP_KEY_F12);
    click(100, 100);
    emp_check(view_has(first, "800 x 400 px"), "the inspector works in the first window");

    emp_check(emp_window_open(NULL, &window) == EMP_OK && emp_window_close(window) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && view_is_open(first),
              "the close of a different window does not close the inspector");
}

static void stop_inspector(lv_event_t *event)
{
    unsigned int *calls = lv_event_get_user_data(event);
    (*calls)++;
    emp_check(emp_inspector_stop() == EMP_OK, "a callback stops the inspector");
}

/* The app gets the position of the mouse again. LVGL accepts no new event of a device while it handles one. */
static void check_stop_of_inspector(void)
{
    static const lv_event_code_t codes[] = {LV_EVENT_KEY, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_CLICKED,
                                            LV_EVENT_PRESS_LOST};
    for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) {
        unsigned int calls = 0;
        lv_obj_t *screen = emp_test_screen();
        lv_obj_t *button = add_box(screen, 20, 20, 200, 100);
        lv_obj_t *other = add_box(screen, 20, 200, 200, 100);
        lv_group_add_obj(emp_display_focus_group(lv_obj_get_display(button)), button);
        lv_group_focus_obj(button);
        emp_check(emp_test_mouse_move(100, 60) == EMP_OK && lv_obj_has_state(button, LV_STATE_HOVERED),
                  "the mouse is on the button");
        const bool is_key = codes[i] == LV_EVENT_KEY;
        lv_obj_set_press_lock(button, codes[i] != LV_EVENT_PRESS_LOST);
        emp_check(is_key || emp_test_mouse_button(true) == EMP_OK, "the user holds the mouse button");
        emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
        press_key(EMP_KEY_F12);
        (void)lv_obj_add_event_cb(button, stop_inspector, codes[i], &calls);
        emp_check(emp_test_mouse_move(100, 260) == EMP_OK, "the user moves the mouse");
        emp_check((is_key ? emp_test_key(LV_KEY_LEFT, 0) : emp_test_mouse_button(false)) == EMP_OK,
                  "the user causes the callback");
        emp_check(emp_test_run(0) == EMP_OK && calls > 0U && !view_is_open(screen), "the inspector is closed");
        /* During a press, the app got the movement. LVGL then changes the hover state after the next one. */
        emp_check(!is_key || (lv_obj_has_state(other, LV_STATE_HOVERED) && !lv_obj_has_state(button, LV_STATE_HOVERED)),
                  "the hover state follows the mouse again");
        lv_obj_clean(screen);
    }
}

static void stop_app(lv_event_t *event)
{
    (void)event;
    emp_check(emp_stop() == EMP_OK, "a callback stops the app");
}

/* The hover state of a button returns when the inspector closes. This also calls the app. */
static void check_stop_in_callback(void)
{
    static const lv_event_code_t codes[] = {LV_EVENT_KEY, LV_EVENT_HOVER_OVER};
    for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) {
        lv_obj_t *button = add_box(emp_test_screen(), 20, 20, 200, 100);
        lv_group_add_obj(emp_display_focus_group(lv_obj_get_display(button)), button);
        lv_group_focus_obj(button);
        (void)lv_obj_add_event_cb(button, stop_app, codes[i], NULL);
        press_key(EMP_KEY_F12);
        click(100, 60);
        emp_check(view_has(emp_test_screen(), "200 x 100 px"), "the inspector shows the button");
        const emp_result_t result =
            codes[i] == LV_EVENT_KEY ? emp_test_text("a") : emp_test_key(EMP_KEY_F12, 0);
        emp_check(result == EMP_OK || result == EMP_ERROR_NOT_STARTED, "the user causes the callback");
        emp_check(emp_inspector_stop() == EMP_ERROR_NOT_STARTED, "the app stopped while the inspector was open");
        (void)emp_test_stop(); /* The app stopped already. */
        emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK &&
                      emp_inspector_start(0) == EMP_OK,
                  "the app starts again");
    }
}

/* The inspector is still open. */
static void check_new_start(void)
{
    press_key(EMP_KEY_F12);
    emp_check(emp_test_stop() == EMP_OK, "the app stops while the inspector is open");
    emp_check(emp_inspector_start(0) == EMP_ERROR_NOT_STARTED && emp_inspector_stop() == EMP_ERROR_NOT_STARTED,
              "the inspector needs an app");
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the app starts again");
    press_key(EMP_KEY_F12);
    emp_check(!view_is_open(emp_test_screen()), "emp_stop ends the inspector");
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts again");
    press_key(EMP_KEY_F12);
    emp_check(view_is_open(emp_test_screen()), "the inspector works in the new app");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    check_key();
    check_selection();
    check_text_of_button();
    check_dialog();
    check_windows();
    press_key(EMP_KEY_F12);
    check_stop_of_inspector();
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
    check_stop_in_callback();
    check_new_start();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
