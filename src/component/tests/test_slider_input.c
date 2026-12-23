/* The mouse, a finger and the keyboard move the slider, and the callbacks can delete or change it. */

#include <emp_internal/input.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <math.h>
#include <stddef.h>

/* The slider is at the left top corner of the window. It has the values 0 to 10. The center of its knob moves from
 * x = 8 to x = 152, thus one step is 14.4 pixels. */
#define X_OF_0 8.0f
#define X_OF_5 80.0f
#define X_OF_6 94.0f
#define X_OF_7 109.0f
#define X_OF_10 152.0f
#define Y 12.0f

typedef struct app {
    unsigned int changes;
    unsigned int commits;
    double changed;   /* the last value of on_change */
    double committed; /* the last value of on_commit */
    lv_obj_t *slider;
    emp_window_t *window;
} app_t;

static bool is_equal(double first, double second)
{
    return fabs(first - second) <= 0.0;
}

static void on_change(lv_obj_t *slider, double value, void *user_data)
{
    app_t *app = user_data;
    app->changes++;
    app->changed = value;
    app->slider = slider;
    emp_check(is_equal(emp_slider_value(slider), value), "the slider has the new value in on_change");
}

static void on_commit(lv_obj_t *slider, double value, void *user_data)
{
    app_t *app = user_data;
    app->commits++;
    app->committed = value;
    app->slider = slider;
}

static bool has_calls(const app_t *app, unsigned int changes, unsigned int commits, double value)
{
    return app->changes == changes && app->commits == commits && (changes == 0U || is_equal(app->changed, value)) &&
           (commits == 0U || is_equal(app->committed, value));
}

/* The slider gets the focus, and thus the keys. */
static lv_obj_t *add_slider(lv_obj_t *parent, emp_slider_fn_t change, emp_slider_fn_t commit, app_t *app)
{
    lv_obj_t *slider = emp_slider_create(parent, &(emp_slider_desc_t){
                                                     .max = 10,
                                                     .value = 5,
                                                     .on_change = change,
                                                     .on_commit = commit,
                                                     .accessible_name = "Slider",
                                                     .user_data = app,
                                                 });
    emp_check(slider != NULL && emp_test_run(20) == EMP_OK, "the app creates a slider");
    lv_group_focus_obj(slider);
    return slider;
}

static void press_mouse(float x)
{
    emp_check(emp_test_mouse_move(x, Y) == EMP_OK && emp_test_mouse_button(true) == EMP_OK, "the user presses the mouse");
}

static void release_mouse(void)
{
    emp_check(emp_test_mouse_button(false) == EMP_OK, "the user releases the mouse");
}

/* --- Mouse and touch --- */

static void check_mouse(void)
{
    app_t app = {0};
    lv_obj_t *slider = add_slider(emp_test_screen(), on_change, on_commit, &app);
    press_mouse(X_OF_5);
    emp_check(has_calls(&app, 0, 0, 0) && lv_obj_has_state(slider, LV_STATE_PRESSED),
              "a press on the center of the knob changes nothing");
    emp_check(emp_test_mouse_move(X_OF_5 + 2.0f, Y) == EMP_OK && has_calls(&app, 0, 0, 0),
              "a small movement stays on the same step");
    emp_check(emp_test_mouse_move(X_OF_6, Y) == EMP_OK && has_calls(&app, 1, 0, 6) && app.slider == slider,
              "a movement to the next step reports the change before the release");
    emp_check(emp_test_mouse_move(X_OF_7, 200) == EMP_OK && has_calls(&app, 2, 0, 7),
              "the drag continues outside of the slider");
    emp_check(emp_test_run(500) == EMP_OK && app.changes == 2U, "a mouse that does not move changes nothing");
    emp_check(emp_test_mouse_move(319, Y) == EMP_OK && has_calls(&app, 3, 0, 10), "the drag stops at max");
    release_mouse();
    emp_check(has_calls(&app, 3, 1, 10) && !lv_obj_has_state(slider, LV_STATE_PRESSED), "the release ends the drag");

    press_mouse(X_OF_0);
    emp_check(app.changes == 4U && app.commits == 1U && is_equal(app.changed, 0), "a press on the track moves the knob");
    release_mouse();
    emp_check(has_calls(&app, 4, 2, 0), "a click on the track is a full change");
    press_mouse(X_OF_0);
    release_mouse();
    emp_check(has_calls(&app, 4, 2, 0), "a click without a change calls nothing");
    emp_check(emp_test_mouse_move(X_OF_10, Y) == EMP_OK && has_calls(&app, 4, 2, 0), "a mouse without a button does nothing");

    lv_obj_set_state(slider, LV_STATE_DISABLED, true);
    press_mouse(X_OF_5);
    release_mouse();
    emp_check(has_calls(&app, 4, 2, 0) && is_equal(emp_slider_value(slider), 0), "the mouse cannot move a disabled slider");
    lv_obj_delete(slider);
}

static void check_touch(void)
{
    app_t app = {0};
    lv_obj_t *slider = add_slider(emp_test_screen(), on_change, on_commit, &app);
    emp_check(emp_test_touch(1, true, X_OF_6, Y) == EMP_OK && emp_test_touch(1, true, X_OF_7, Y) == EMP_OK &&
                  has_calls(&app, 2, 0, 7),
              "a finger moves the slider");
    emp_check(emp_test_touch(1, false, X_OF_7, Y) == EMP_OK && has_calls(&app, 2, 1, 7), "the finger ends the drag");
    lv_obj_delete(slider);
}

/* The panel can scroll in both directions. */
static void check_scroll(void)
{
    static const emp_style_t panel_style = {.w = 60, .h = 30};
    static const emp_style_t content_style = {.w = 200, .h = 200};
    app_t app = {0};
    lv_obj_t *panel = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(panel);
    lv_obj_t *content = lv_obj_create(panel);
    lv_obj_remove_style_all(content);
    emp_check(emp_style_apply(panel, &panel_style) == EMP_OK && emp_style_apply(content, &content_style) == EMP_OK,
              "the panel accepts the style");
    lv_obj_t *slider = add_slider(panel, on_change, on_commit, &app);
    for (int finger = 0; finger < 2; finger++) {
        const bool is_touch = finger == 1;
        for (int i = 0; i <= 10; i++) {
            const float x = X_OF_10 - 10.0f * (float)i;
            const float y = Y + 6.0f * (float)i;
            emp_check((is_touch ? emp_test_touch(1, true, x, y) : emp_test_mouse_move(x, y)) == EMP_OK &&
                          (is_touch || i > 0 || emp_test_mouse_button(true) == EMP_OK) && emp_test_run(10) == EMP_OK,
                      "the user drags the slider");
        }
        emp_check((is_touch ? emp_test_touch(1, false, 52, 72) : emp_test_mouse_button(false)) == EMP_OK &&
                      emp_test_run(500) == EMP_OK,
                  "the user ends the drag");
        emp_check(lv_obj_get_scroll_x(panel) == 0 && lv_obj_get_scroll_y(panel) == 0 &&
                      is_equal(emp_slider_value(slider), 3),
                  "a drag moves the slider and not the panel");
    }
    emp_check(emp_test_mouse_move(X_OF_5, Y) == EMP_OK && emp_test_mouse_wheel(-1) == EMP_OK && emp_test_run(10) == EMP_OK &&
                  lv_obj_get_scroll_y(panel) > 0,
              "the mouse wheel above the slider scrolls the panel");
    lv_obj_delete(panel);
}

/* --- Keyboard --- */

typedef struct key_case {
    const char *name;
    uint32_t key;
    double value; /* The value before is 50, in the range 0 to 100. */
} key_case_t;

static void check_keys(void)
{
    static const key_case_t cases[] = {
        {"Right adds a step", LV_KEY_RIGHT, 55},
        {"Up adds a step", LV_KEY_UP, 55},
        {"Left subtracts a step", LV_KEY_LEFT, 45},
        {"Down subtracts a step", LV_KEY_DOWN, 45},
        {"Page Up adds a tenth of the steps", EMP_KEY_PAGE_UP, 60},
        {"Page Down subtracts a tenth of the steps", EMP_KEY_PAGE_DOWN, 40},
        {"Home selects min", LV_KEY_HOME, 0},
        {"End selects max", LV_KEY_END, 100},
    };
    app_t app = {0};
    lv_obj_t *slider = emp_slider_create(emp_test_screen(), &(emp_slider_desc_t){.step = 5,
                                                                                 .on_change = on_change,
                                                                                 .on_commit = on_commit,
                                                                                 .accessible_name = "Slider",
                                                                                 .user_data = &app});
    lv_group_focus_obj(slider);
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        app = (app_t){0};
        emp_check(emp_slider_set_value(slider, 50) == EMP_OK && emp_test_key(cases[i].key, 0) == EMP_OK &&
                      has_calls(&app, 1, 1, cases[i].value) && is_equal(emp_slider_value(slider), cases[i].value),
                  cases[i].name);
    }
    app = (app_t){0};
    emp_check(emp_slider_set_value(slider, 100) == EMP_OK && emp_test_key(LV_KEY_RIGHT, 0) == EMP_OK &&
                  emp_test_key(EMP_KEY_PAGE_UP, 0) == EMP_OK && emp_test_key(LV_KEY_END, 0) == EMP_OK &&
                  has_calls(&app, 0, 0, 0),
              "a key at the end of the range calls nothing");
    emp_check(emp_test_mouse_move(X_OF_0, Y) == EMP_OK && emp_test_key(LV_KEY_ENTER, 0) == EMP_OK &&
                  emp_test_text(" a") == EMP_OK && has_calls(&app, 0, 0, 0) && is_equal(emp_slider_value(slider), 100),
              "Enter, Space and characters do not move the slider");
    lv_obj_set_state(slider, LV_STATE_DISABLED, true);
    emp_check(emp_test_key(LV_KEY_LEFT, 0) == EMP_OK && has_calls(&app, 0, 0, 0), "a disabled slider ignores the keys");
    lv_obj_delete(slider);
}

/* The testkit can hold only characters. Thus the test sends the events of a held arrow key to a second window. */
static void check_held_key(void)
{
    app_t app = {0};
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &app.window) == EMP_OK &&
                  emp_test_select_window(app.window) == EMP_OK,
              "a second window opens");
    lv_obj_t *slider = add_slider(emp_test_screen(), on_change, on_commit, &app);
    emp_input_t input = {.kind = EMP_INPUT_KEY, .key = LV_KEY_RIGHT, .pressed = true};
    for (int i = 0; i < 4; i++) {
        emp_check(emp_window_input(app.window, &input) == EMP_OK, "the user holds the key");
        input.repeated = true;
    }
    input.pressed = false;
    emp_check(emp_window_input(app.window, &input) == EMP_OK && has_calls(&app, 4, 4, 9) &&
                  is_equal(emp_slider_value(slider), 9),
              "a held key moves the slider again and again, and each change is final");
    emp_check(emp_window_close(app.window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK, "the window closes");
}

static void check_focus(void)
{
    app_t app = {0};
    lv_obj_t *slider = add_slider(emp_test_screen(), on_change, on_commit, &app);
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Button"});
    lv_obj_set_pos(button, 0, 100);
    press_mouse(X_OF_5);
    release_mouse();
    emp_check(emp_test_run(1000) == EMP_OK && lv_obj_has_state(slider, LV_STATE_FOCUSED) &&
                  lv_obj_get_style_outline_width(slider, LV_PART_KNOB) != 2,
              "a click moves the focus, but shows no ring");
    emp_check(emp_test_mouse_move(300, 200) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK &&
                  emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_run(1000) == EMP_OK &&
                  lv_obj_get_style_outline_width(slider, LV_PART_KNOB) == 2 &&
                  lv_obj_get_style_outline_opa(slider, LV_PART_KNOB) == LV_OPA_COVER &&
                  lv_obj_get_style_outline_width(slider, LV_PART_MAIN) == 0,
              "Tab shows the ring on the knob");
    lv_obj_delete(button);
    lv_obj_delete(slider);
}

/* --- What the callbacks can do --- */

static void delete_slider(lv_obj_t *slider, double value, void *user_data)
{
    on_change(slider, value, user_data);
    lv_obj_delete(slider);
}

static void delete_parent(lv_obj_t *slider, double value, void *user_data)
{
    on_change(slider, value, user_data);
    lv_obj_delete(lv_obj_get_parent(slider));
}

static void close_window(lv_obj_t *slider, double value, void *user_data)
{
    const app_t *app = user_data;
    on_change(slider, value, user_data);
    emp_check(emp_window_close(app->window) == EMP_OK, "the callback closes the window");
}

typedef enum moment {
    AT_PRESS,
    AT_MOVE,
    AT_RELEASE,
    AT_KEY,
    MOMENT_COUNT
} moment_t;

/* Changes the value at one moment. All later events of the input find no slider if the callback deletes it. */
static void change_at(moment_t moment)
{
    emp_result_t result = EMP_OK;
    if (moment == AT_KEY) {
        result = emp_test_key(LV_KEY_LEFT, 0);
    } else {
        const float press = moment == AT_PRESS ? X_OF_0 : X_OF_5;
        const float move = moment == AT_MOVE ? X_OF_0 : press;
        const float release = moment == AT_RELEASE ? X_OF_0 : move;
        result = emp_test_touch(1, true, press, Y);
        result = result == EMP_OK ? emp_test_touch(1, true, move, Y) : result;
        result = result == EMP_OK ? emp_test_touch(1, false, release, Y) : result;
    }
    emp_check(result == EMP_OK, "the app handles the input");
}

static void check_delete(moment_t moment, bool in_commit)
{
    app_t app = {0};
    (void)add_slider(emp_test_screen(), in_commit ? NULL : delete_slider, in_commit ? delete_slider : on_commit, &app);
    change_at(moment);
    emp_check(emp_test_run(50) == EMP_OK && app.changes == 1U && app.commits == 0U &&
                  lv_obj_get_child_count(emp_test_screen()) == 0U,
              "the callback can delete the slider, and no more callbacks run");

    app = (app_t){0};
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, 200, 40);
    (void)add_slider(box, in_commit ? NULL : delete_parent, in_commit ? delete_parent : on_commit, &app);
    change_at(moment);
    emp_check(emp_test_run(50) == EMP_OK && app.changes == 1U && app.commits == 0U &&
                  lv_obj_get_child_count(emp_test_screen()) == 0U,
              "the callback can delete the parent of the slider");
}

/* A window that is closed accepts no more input, thus the last event of the user must change the value. */
static void check_close(bool with_key, bool in_commit)
{
    app_t app = {0};
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &app.window) == EMP_OK &&
                  emp_test_select_window(app.window) == EMP_OK,
              "a second window opens");
    (void)add_slider(emp_test_screen(), in_commit ? NULL : close_window, in_commit ? close_window : on_commit, &app);
    if (with_key) {
        const emp_input_t press = {.kind = EMP_INPUT_KEY, .key = LV_KEY_LEFT, .pressed = true};
        emp_check(emp_window_input(app.window, &press) == EMP_OK, "the user presses a key");
    } else {
        change_at(AT_RELEASE);
    }
    emp_check(app.changes == 1U && app.commits <= 1U && emp_window_screen(app.window) == NULL,
              "the callback can close the window");
    emp_check(emp_test_select_window(NULL) == EMP_OK && emp_test_run(50) == EMP_OK, "the test uses the first window again");
}

/* The app does not permit values above 6. */
static void limit_value(lv_obj_t *slider, double value, void *user_data)
{
    on_change(slider, value, user_data);
    if (value > 6) {
        emp_check(emp_slider_set_value(slider, 6) == EMP_OK, "the callback sets a different value");
    }
}

static void check_change_in_callback(void)
{
    app_t app = {0};
    lv_obj_t *slider = add_slider(emp_test_screen(), limit_value, on_commit, &app);
    press_mouse(X_OF_10);
    emp_check(emp_test_run(200) == EMP_OK, "the user holds the mouse");
    release_mouse();
    emp_check(app.changes == 1U && app.commits == 1U && is_equal(app.committed, 6) &&
                  is_equal(emp_slider_value(slider), 6),
              "the callback can set a different value, and on_commit reports this value");
    lv_obj_delete(slider);
}

/* --- Drawing and memory --- */

static void check_steady_frame(void)
{
    app_t app = {0};
    lv_obj_t *slider = add_slider(emp_test_screen(), on_change, on_commit, &app);
    press_mouse(X_OF_0);
    emp_check(emp_test_mouse_move(X_OF_10, Y) == EMP_OK && emp_test_run(1000) == EMP_OK, "the user drags the slider");
    const uint64_t before = emp_test_own_allocation_count();
    uint32_t frames = emp_test_frame_count();
    for (int i = 0; i < 10; i++) {
        emp_check(emp_test_mouse_move(i % 2 == 0 ? X_OF_0 : X_OF_10, Y) == EMP_OK && emp_test_run(20) == EMP_OK,
                  "the user drags the slider again");
    }
    emp_check(emp_test_frame_count() >= frames + 10U && emp_test_own_allocation_count() == before,
              "a drag draws frames and allocates no memory");
    frames = emp_test_frame_count();
    emp_check(emp_slider_set_value(slider, emp_slider_value(slider)) == EMP_OK && emp_test_run(200) == EMP_OK &&
                  emp_test_frame_count() == frames,
              "a slider that does not change draws no frame");
    release_mouse();
    lv_obj_delete(slider);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_mouse();
    check_touch();
    check_scroll();
    check_keys();
    check_held_key();
    check_focus();
    for (int moment = 0; moment < MOMENT_COUNT; moment++) {
        check_delete((moment_t)moment, false);
        check_delete((moment_t)moment, true);
    }
    for (int i = 0; i < 4; i++) {
        check_close(i % 2 == 0, i < 2);
    }
    check_change_in_callback();
    check_steady_frame();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
