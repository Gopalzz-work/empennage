/* A click calls the callback one time for each kind of input, and the callback can delete or change the button. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>
#include <string.h>

typedef struct app {
    unsigned int clicks;
    lv_obj_t *clicked;
    emp_window_t *window;
} app_t;

static void count_click(lv_obj_t *button, void *user_data)
{
    app_t *app = user_data;
    app->clicks++;
    app->clicked = button;
}

/* --- The user --- */

typedef enum input {
    MOUSE,
    TOUCH,
    ENTER,
    SPACE,
    INPUT_COUNT
} input_t;

static const char *const input_names[INPUT_COUNT] = {
    [MOUSE] = "the mouse clicks one time",
    [TOUCH] = "a finger clicks one time",
    [ENTER] = "Enter clicks one time",
    [SPACE] = "Space clicks one time",
};

/* The button is at the left top corner of the window. A key goes to the button because it has the focus. */
static void click_with(input_t input)
{
    emp_result_t result = EMP_OK;
    switch (input) {
    case MOUSE:
        result = emp_test_mouse_move(10, 10);
        result = result == EMP_OK ? emp_test_mouse_button(true) : result;
        result = result == EMP_OK ? emp_test_mouse_button(false) : result;
        break;
    case TOUCH:
        result = emp_test_touch(1, true, 10, 10);
        result = result == EMP_OK ? emp_test_touch(1, false, 10, 10) : result;
        break;
    case ENTER:
        result = emp_test_key(LV_KEY_ENTER, 0);
        break;
    default:
        result = emp_test_text(" ");
        break;
    }
    emp_check(result == EMP_OK && emp_test_run(20) == EMP_OK, "the app handles the input");
}

static lv_obj_t *add_button(lv_obj_t *parent, void (*on_click)(lv_obj_t *button, void *user_data), app_t *app)
{
    lv_obj_t *button = emp_button_create(parent, &(emp_button_desc_t){
                                                     .text = "Button",
                                                     .on_click = on_click,
                                                     .user_data = app,
                                                 });
    emp_check(button != NULL, "the app creates a button");
    return button;
}

/* --- One click --- */

static void check_inputs(void)
{
    app_t app = {0};
    lv_obj_t *button = add_button(emp_test_screen(), count_click, &app);
    for (int input = 0; input < INPUT_COUNT; input++) {
        app = (app_t){0};
        click_with((input_t)input);
        emp_check(app.clicks == 1U && app.clicked == button, input_names[input]);
    }
    emp_check(!lv_obj_has_state(button, LV_STATE_PRESSED), "the pressed state ends");

    app.clicks = 0;
    emp_check(emp_test_hold_text(" ", 10) == EMP_OK && app.clicks == 1U, "a held Space key is one click");
    emp_check(emp_test_text(" ") == EMP_OK && app.clicks == 2U, "the next press of Space is a new click");
    emp_check(emp_test_text("a") == EMP_OK && emp_test_key(LV_KEY_DOWN, 0) == EMP_OK && app.clicks == 2U,
              "other keys do not click");

    lv_obj_set_state(button, LV_STATE_DISABLED, true);
    for (int input = 0; input < INPUT_COUNT; input++) {
        click_with((input_t)input);
    }
    emp_check(app.clicks == 2U && !lv_obj_has_state(button, LV_STATE_PRESSED), "a disabled button does not click");
    lv_obj_set_state(button, LV_STATE_DISABLED, false);
    click_with(MOUSE);
    emp_check(app.clicks == 3U, "the app can enable the button again");
    lv_obj_delete(button);
}

/* The user can change the decision before the release. */
static void check_cancel(void)
{
    app_t app = {0};
    lv_obj_t *button = add_button(emp_test_screen(), count_click, &app);
    emp_check(emp_test_mouse_move(10, 10) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  lv_obj_has_state(button, LV_STATE_PRESSED),
              "the mouse presses the button");
    emp_check(emp_test_mouse_move(300, 200) == EMP_OK && !lv_obj_has_state(button, LV_STATE_PRESSED),
              "the pressed state ends when the mouse leaves the button");
    emp_check(emp_test_mouse_button(false) == EMP_OK && app.clicks == 0U, "a release outside of the button is no click");

    emp_check(emp_test_mouse_button(true) == EMP_OK && emp_test_mouse_move(10, 10) == EMP_OK &&
                  !lv_obj_has_state(button, LV_STATE_PRESSED) && emp_test_mouse_button(false) == EMP_OK &&
                  app.clicks == 0U,
              "a press that starts outside of the button is no click");
    click_with(MOUSE);
    emp_check(app.clicks == 1U, "the next click works");
    lv_obj_delete(button);
}

/* --- Focus --- */

/* The color of the ring has its final value after the transition. */
static bool shows_ring(const lv_obj_t *button)
{
    emp_check(emp_test_run(1000) == EMP_OK, "the app shows the focus");
    return lv_obj_get_style_outline_width(button, LV_PART_MAIN) == 2 &&
           lv_obj_get_style_outline_opa(button, LV_PART_MAIN) == LV_OPA_COVER;
}

static void check_focus(void)
{
    app_t app = {0};
    lv_obj_t *first = add_button(emp_test_screen(), count_click, &app);
    lv_obj_t *disabled = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Off", .disabled = true});
    lv_obj_t *last = add_button(emp_test_screen(), count_click, &app);
    lv_obj_set_pos(disabled, 0, 60);
    lv_obj_set_pos(last, 0, 120);

    emp_check(emp_test_click(first) == EMP_OK && lv_obj_has_state(first, LV_STATE_FOCUSED) && !shows_ring(first),
              "a click moves the focus, but shows no ring");
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && shows_ring(last) && !shows_ring(first),
              "Tab moves the focus to the next enabled button and shows the ring");
    emp_check(emp_test_key(LV_KEY_NEXT, EMP_MODIFIER_SHIFT) == EMP_OK && shows_ring(first) && !shows_ring(last),
              "Shift and Tab move the focus back");
    app.clicked = NULL;
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && app.clicked == first, "the button with the ring gets the keys");
    lv_obj_clean(emp_test_screen());
}

static void check_scroll(void)
{
    app_t app = {0};
    static const emp_style_t list_style = {.w = 50, .h = 20, .flow = EMP_COLUMN, .gap = 2, .pad = 2};
    lv_obj_t *list = lv_obj_create(emp_test_screen());
    emp_check(emp_style_apply(list, &list_style) == EMP_OK, "the list accepts the style");
    lv_obj_t *buttons[5];
    for (size_t i = 0; i < 5U; i++) {
        buttons[i] = add_button(list, count_click, &app);
    }
    emp_check(emp_test_run(0) == EMP_OK && !lv_obj_is_visible(buttons[4]), "the last button is below the edge of the list");
    emp_check(emp_test_key(LV_KEY_NEXT, EMP_MODIFIER_SHIFT) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  lv_obj_has_state(buttons[4], LV_STATE_FOCUSED) && lv_obj_is_visible(buttons[4]),
              "the list scrolls until the button with the focus is visible");
    lv_obj_clean(emp_test_screen());
}

/* --- What the callback can do --- */

static void delete_button(lv_obj_t *button, void *user_data)
{
    count_click(button, user_data);
    lv_obj_delete(button);
}

static void delete_parent(lv_obj_t *button, void *user_data)
{
    count_click(button, user_data);
    lv_obj_delete(lv_obj_get_parent(button));
}

static void close_window(lv_obj_t *button, void *user_data)
{
    const app_t *app = user_data;
    count_click(button, user_data);
    emp_check(emp_window_close(app->window) == EMP_OK, "the callback closes the window");
}

static void change_button(lv_obj_t *button, void *user_data)
{
    count_click(button, user_data);
    emp_check(emp_button_set_text(button, NULL) == EMP_OK && emp_button_set_text(button, "Clicked") == EMP_OK,
              "the callback changes the text");
    lv_obj_set_state(button, LV_STATE_DISABLED, true);
}

static void check_delete(input_t input)
{
    app_t app = {0};
    lv_group_focus_obj(add_button(emp_test_screen(), delete_button, &app));
    click_with(input);
    emp_check(app.clicks == 1U && lv_obj_get_child_count(emp_test_screen()) == 0U, "the callback can delete the button");

    static const emp_style_t box_style = {.w = 40, .h = 20};
    app.clicks = 0;
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &box_style) == EMP_OK, "the box accepts the style");
    lv_group_focus_obj(add_button(box, delete_parent, &app));
    click_with(input);
    emp_check(app.clicks == 1U && lv_obj_get_child_count(emp_test_screen()) == 0U,
              "the callback can delete the parent of the button");
}

static void check_close(input_t input)
{
    app_t app = {0};
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &app.window) == EMP_OK &&
                  emp_test_select_window(app.window) == EMP_OK,
              "a second window opens");
    lv_group_focus_obj(add_button(emp_test_screen(), close_window, &app));
    click_with(input);
    emp_check(app.clicks == 1U && emp_window_screen(app.window) == NULL, "the callback can close the window");
    emp_check(emp_test_select_window(NULL) == EMP_OK, "the test uses the first window again");
}

static void check_change(input_t input)
{
    app_t app = {0};
    lv_obj_t *button = add_button(emp_test_screen(), change_button, &app);
    lv_group_focus_obj(button);
    click_with(input);
    emp_check(app.clicks == 1U && strcmp(emp_accessibility_name(button), "Clicked") == 0 &&
                  lv_obj_has_state(button, LV_STATE_DISABLED),
              "the callback can change and disable the button");
    lv_obj_delete(button);
}

/* --- Memory --- */

static void check_steady_frame(void)
{
    app_t app = {0};
    lv_obj_t *button = add_button(emp_test_screen(), count_click, &app);
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK, "the user presses Tab");
    click_with(MOUSE); /* The first frame with each state loads the glyphs. */
    const uint64_t before = emp_test_own_allocation_count();
    const uint32_t frames = emp_test_frame_count();
    for (int i = 0; i < 3; i++) {
        for (int input = 0; input < INPUT_COUNT; input++) {
            click_with((input_t)input);
        }
    }
    emp_check(app.clicks == 13U && emp_test_frame_count() > frames, "the button draws its states");
    emp_check(emp_test_own_allocation_count() == before, "a change of the state allocates no memory");
    lv_obj_delete(button);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_inputs();
    check_cancel();
    check_focus();
    check_scroll();
    for (int input = 0; input < INPUT_COUNT; input++) {
        check_delete((input_t)input);
        check_close((input_t)input);
        check_change((input_t)input);
    }
    check_steady_frame();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
