/* A finger works like a mouse. More fingers cause no error and no wrong click. */

#include <empennage/testkit.h>
#include <lvgl.h>

static void count_click(lv_event_t *event)
{
    unsigned int *clicks = lv_event_get_user_data(event);
    (*clicks)++;
}

static lv_obj_t *make_button(int32_t x, unsigned int *clicks)
{
    lv_obj_t *button = lv_button_create(emp_test_screen());
    lv_obj_set_pos(button, x, 0);
    lv_obj_set_size(button, 100, 100);
    emp_check(lv_obj_add_event_cb(button, count_click, LV_EVENT_CLICKED, clicks) != NULL,
              "the button accepts a callback");
    return button;
}

static void check_fingers(void)
{
    unsigned int clicks[2] = {0};
    lv_obj_t *first = make_button(0, &clicks[0]);
    lv_obj_t *second = make_button(200, &clicks[1]);

    emp_check(emp_test_touch(1, true, 50, 50) == EMP_OK, "a finger touches the first button");
    emp_check(lv_obj_has_state(first, LV_STATE_PRESSED), "the button has the pressed state");
    emp_check(emp_test_touch(2, true, 250, 50) == EMP_OK, "a second finger touches the second button");
    emp_check(!lv_obj_has_state(second, LV_STATE_PRESSED), "the second finger has no effect");
    emp_check(emp_test_mouse_move(250, 50) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && clicks[1] == 0U,
              "the mouse has no effect during a touch");

    emp_check(emp_test_touch(1, false, 50, 50) == EMP_OK, "the first finger leaves the screen");
    emp_check(clicks[0] == 1U, "the touch is a click");
    emp_check(!lv_obj_has_state(first, LV_STATE_HOVERED), "a widget has no hover state after a touch");

    emp_check(emp_test_touch(2, true, 260, 50) == EMP_OK && emp_test_touch(2, false, 260, 50) == EMP_OK,
              "the second finger moves and leaves the screen");
    emp_check(clicks[1] == 0U, "the second finger clicks nothing");

    emp_check(emp_test_touch(2, true, 250, 50) == EMP_OK && emp_test_touch(2, false, 250, 50) == EMP_OK,
              "the second finger touches the screen again");
    emp_check(clicks[1] == 1U, "it is then the first finger");
    lv_obj_delete(first);
    lv_obj_delete(second);
}

/* Adds a list to the selected window, and moves it with a finger that then leaves the screen. The list still glides. */
static lv_obj_t *swipe_list(void)
{
    lv_obj_t *list = lv_obj_create(emp_test_screen());
    lv_obj_set_size(list, 200, 200);
    lv_obj_t *content = lv_obj_create(list);
    lv_obj_set_size(content, 100, 1000);
    emp_check(emp_test_run(10) == EMP_OK, "the app runs");

    emp_check(emp_test_touch(1, true, 100, 150) == EMP_OK, "a finger touches the list");
    for (int y = 140; y >= 50; y -= 10) {
        emp_check(emp_test_touch(1, true, 100, (float)y) == EMP_OK && emp_test_run(10) == EMP_OK, "the finger moves up");
    }
    emp_check(lv_obj_get_scroll_y(list) > 50, "the list moves with the finger");
    emp_check(emp_test_touch(1, false, 100, 50) == EMP_OK, "the finger leaves the screen");
    emp_check(lv_anim_count_running() > 0, "the list glides");
    return list;
}

static void check_scroll(void)
{
    lv_obj_t *list = swipe_list();
    emp_check(emp_test_run(2000) == EMP_OK && lv_anim_count_running() == 0, "the list stops");
    lv_obj_delete(list);
}

/* LVGL keeps an animation for the input device while the list glides, and lv_indev_delete does not delete it. */
static void check_close_while_list_glides(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "List", .width = 300, .height = 300}, &window) == EMP_OK &&
                  emp_test_select_window(window) == EMP_OK,
              "a second window opens");
    (void)swipe_list();
    emp_check(emp_test_select_window(NULL) == EMP_OK && emp_window_close(window) == EMP_OK && emp_test_run(20) == EMP_OK,
              "the window closes");
    emp_check(lv_anim_count_running() == 0, "no animation uses the deleted input device");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_fingers();
    check_scroll();
    check_close_while_list_glides();
    (void)swipe_list(); /* The app stops while the list glides. The address sanitizer finds an error in this case. */
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
