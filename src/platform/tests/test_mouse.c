/* The mouse reaches the widgets: hover, press, click and wheel. */

#include <empennage/testkit.h>
#include <lvgl.h>

typedef struct counts {
    unsigned int pressed;
    unsigned int clicked;
    unsigned int double_clicked;
} counts_t;

static void count_event(lv_event_t *event)
{
    counts_t *counts = lv_event_get_user_data(event);
    const lv_event_code_t code = lv_event_get_code(event);
    counts->pressed += code == LV_EVENT_PRESSED ? 1U : 0U;
    counts->clicked += code == LV_EVENT_CLICKED ? 1U : 0U;
    counts->double_clicked += code == LV_EVENT_DOUBLE_CLICKED ? 1U : 0U;
}

/* Makes a widget without a theme, thus its size and position are exact. */
static lv_obj_t *make_box(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, width, height);
    return box;
}

static void check_buttons(void)
{
    counts_t counts = {0};
    lv_obj_t *button = make_box(emp_test_screen(), 50, 50, 100, 40);
    emp_check(lv_obj_add_event_cb(button, count_event, LV_EVENT_ALL, &counts) != NULL, "the button accepts a callback");

    emp_check(emp_test_mouse_move(60, 60) == EMP_OK, "the mouse moves");
    emp_check(lv_obj_has_state(button, LV_STATE_HOVERED), "a widget below the mouse has the hover state");
    emp_check(emp_test_mouse_move(10, 10) == EMP_OK, "the mouse moves away");
    emp_check(!lv_obj_has_state(button, LV_STATE_HOVERED), "the hover state ends");

    emp_check(emp_test_mouse_move(149, 89) == EMP_OK, "the mouse moves to the last pixel of the button");
    emp_check(emp_test_mouse_button(true) == EMP_OK, "the user presses the button of the mouse");
    emp_check(lv_obj_has_state(button, LV_STATE_PRESSED), "the widget has the pressed state");
    emp_check(counts.pressed == 1U && counts.clicked == 0U, "a press is not a click");
    emp_check(emp_test_run(100) == EMP_OK, "time passes");
    emp_check(emp_test_mouse_button(false) == EMP_OK, "the user releases the button of the mouse");
    emp_check(!lv_obj_has_state(button, LV_STATE_PRESSED), "the pressed state ends");
    emp_check(counts.clicked == 1U && counts.double_clicked == 0U, "the release is one click");

    emp_check(emp_test_mouse_move(150, 60) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK,
              "the user clicks next to the button");
    emp_check(counts.clicked == 1U, "a click next to the widget has no effect");
    lv_obj_delete(button);
}

static void check_scale(void)
{
    counts_t counts = {0};
    emp_check(emp_test_set_scale(2.0f) == EMP_OK, "the display scale changes");
    lv_obj_t *button = make_box(emp_test_screen(), 100, 100, 200, 80); /* display pixels */
    emp_check(lv_obj_add_event_cb(button, count_event, LV_EVENT_ALL, &counts) != NULL, "the button accepts a callback");
    emp_check(emp_test_mouse_move(149, 89) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK,
              "the user clicks a position in logical pixels");
    emp_check(counts.clicked == 1U, "the position uses the display scale");
    emp_check(emp_test_click(button) == EMP_OK && counts.clicked == 2U, "emp_test_click works with a display scale");
    lv_obj_delete(button);
    emp_check(emp_test_set_scale(1.0f) == EMP_OK, "the display scale changes back");
}

static void check_wheel(void)
{
    lv_obj_t *outer = make_box(emp_test_screen(), 0, 0, 200, 200);
    (void)make_box(outer, 0, 0, 100, 1000);
    lv_obj_t *inner = make_box(outer, 0, 0, 100, 100);
    (void)make_box(inner, 0, 0, 50, 250);

    emp_check(emp_test_mouse_move(20, 20) == EMP_OK && emp_test_mouse_wheel(-1) == EMP_OK, "the wheel turns down");
    emp_check(lv_obj_get_scroll_y(inner) == 100, "one step moves the widget below the mouse by 100 pixels");
    emp_check(emp_test_mouse_wheel(1) == EMP_OK, "the wheel turns up");
    emp_check(lv_obj_get_scroll_y(inner) == 0, "one step up moves the widget back");
    emp_check(emp_test_mouse_wheel(-10) == EMP_OK, "the wheel turns far down");
    emp_check(lv_obj_get_scroll_y(inner) == 150 && lv_obj_get_scroll_y(outer) == 0, "the widget stops at its end");
    emp_check(emp_test_mouse_wheel(-1) == EMP_OK, "the wheel turns down again");
    emp_check(lv_obj_get_scroll_y(outer) == 100, "at the end, the parent moves");

    lv_obj_scroll_to_y(outer, 0, LV_ANIM_OFF);
    emp_check(emp_test_mouse_move(150, 150) == EMP_OK, "the mouse moves to the parent");
    for (int i = 0; i < 100; i++) {
        emp_check(emp_test_mouse_wheel(-0.005f) == EMP_OK, "a touchpad sends a small part of a step");
    }
    const int32_t position = lv_obj_get_scroll_y(outer);
    emp_check(position >= 49 && position <= 50, "small parts of a step are not lost");
    lv_obj_delete(outer);
    emp_check(emp_test_mouse_wheel(1) == EMP_OK, "a turn without a list has no effect");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_buttons();
    check_scale();
    check_wheel();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
