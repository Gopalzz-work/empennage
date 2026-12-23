/* The image of a display keeps its content, follows the size of the window, and is separate for each window. */

#include <empennage/testkit.h>
#include <empennage/window.h>
#include <lvgl.h>

static lv_obj_t *make_box(int32_t x, int32_t y, uint32_t color)
{
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, 80, 60);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(color), 0);
    return box;
}

/* LVGL draws only the two changed areas again. The other boxes come from the first frame. Returns one of the boxes. */
static lv_obj_t *check_changes(void)
{
    (void)make_box(10, 10, 0xEF4444);
    lv_obj_t *middle = make_box(50, 40, 0x22C55E);
    (void)make_box(90, 70, 0x3B82F6);
    lv_obj_t *corner = make_box(150, 10, 0x000000);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws the first frame");

    lv_obj_set_style_bg_opa(middle, LV_OPA_50, 0);
    lv_obj_set_style_bg_color(corner, lv_color_hex(0xF59E0B), 0);
    emp_check_image("frames_changed");
    return corner;
}

static void check_steady(lv_obj_t *box)
{
    const lv_color_t color = lv_obj_get_style_bg_color(box, 0);
    const uint32_t frames = emp_test_frame_count();
    const uint64_t allocations = emp_test_own_allocation_count();
    for (uint8_t i = 1; i <= 10U; i++) {
        lv_obj_set_style_bg_color(box, lv_color_make(i, i, i), 0);
        emp_check(emp_test_run(10) == EMP_OK, "the app draws a changed color");
    }
    emp_check(emp_test_frame_count() == frames + 10U, "each change of a color draws a frame");
    emp_check(emp_test_own_allocation_count() == allocations, "Empennage allocates no memory in a steady frame");
    lv_obj_set_style_bg_color(box, color, 0);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws the first color again");
}

static void check_idle(void)
{
    const uint32_t frames = emp_test_frame_count();
    const uint64_t allocations = emp_test_allocation_count();
    emp_check(emp_test_run(100) == EMP_OK, "the app runs");
    emp_check(emp_test_frame_count() == frames, "an idle app draws no frame");
    emp_check(emp_test_allocation_count() == allocations, "an idle app allocates no memory");
}

static void check_second_window(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 120, .height = 90}, &window) == EMP_OK,
              "a second window opens");
    emp_check(emp_test_select_window(window) == EMP_OK, "the test selects the second window");
    (void)make_box(20, 15, 0xA855F7);
    emp_check_image("frames_second_window");
    emp_check(emp_window_close(window) == EMP_OK, "the second window closes");
    emp_check(emp_test_select_window(NULL) == EMP_OK, "the test selects the first window");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 240, .height = 160}) == EMP_OK, "the test app starts");
    check_steady(check_changes());
    check_idle();
    check_second_window();
    emp_check(emp_test_resize(280, 180) == EMP_OK, "the window changes its size");
    emp_check_image("frames_resized");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
