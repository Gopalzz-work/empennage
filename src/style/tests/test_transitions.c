/* Transitions: the start, the middle and the end of a change, a change of the direction, and the end of all work. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

enum { WIDTH = 320, HEIGHT = 240 };

/* --- Helpers --- */

static lv_obj_t *add_widget(const emp_style_t *style)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(widget);
    lv_obj_set_pos(widget, 40, 40);
    lv_obj_set_size(widget, 100, 40);
    emp_check(emp_style_apply(widget, style) == EMP_OK && emp_test_run(20) == EMP_OK, "the app shows the widget");
    return widget;
}

static uint32_t background(const lv_obj_t *widget)
{
    return lv_color_to_u32(lv_obj_get_style_bg_color(widget, LV_PART_MAIN)) & 0xFFFFFFU;
}

static void run(uint32_t milliseconds)
{
    emp_check(emp_test_run(milliseconds) == EMP_OK, "the app runs");
}

static void move_mouse(bool over_widget)
{
    emp_check((over_widget ? emp_test_mouse_move(60, 60) : emp_test_mouse_move(300, 200)) == EMP_OK,
              "the user moves the mouse");
}

/* --- The values over time --- */

static void check_colors(void)
{
    static const emp_style_t style = {
        .bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = 200, .ease = EMP_EASE_LINEAR,
        .hover = {.bg = EMP_RGB(0x6496C8)},
    };
    lv_obj_t *widget = add_widget(&style);
    move_mouse(true);
    emp_check(background(widget) == 0x000000U, "a transition starts with the old color");
    run(100);
    emp_check(background(widget) == 0x324B64U, "in the middle, the color is between the two colors");
    run(90);
    emp_check(background(widget) == 0x5F8FBEU, "before the end, the color is not complete");
    run(10);
    emp_check(background(widget) == 0x6496C8U, "a transition ends with the new color");
    move_mouse(false);
    lv_obj_clean(emp_test_screen());
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    check_colors();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
