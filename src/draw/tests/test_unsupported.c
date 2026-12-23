/* The Vulkan renderer reports a draw task that it cannot draw, and it does not use the CPU to draw it. */

#include <empennage/log.h>
#include <empennage/testkit.h>
#include <lvgl.h>

static void count_error(emp_log_level_t level, const char *message, void *user_data)
{
    (void)message;
    unsigned int *count = user_data;
    *count += level == EMP_LOG_ERROR ? 1U : 0U;
}

/* An arc between two boxes. The arc must be missing, and the second box must be there. */
static void draw_shapes(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_draw_fill_dsc_t fill;
    lv_draw_fill_dsc_init(&fill);
    fill.color = lv_color_hex(0x3B82F6);
    lv_draw_fill(layer, &fill, &(lv_area_t){.x1 = 8, .y1 = 8, .x2 = 71, .y2 = 71});

    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.color = lv_color_hex(0xEF4444);
    arc.center = (lv_point_t){80, 60};
    arc.radius = 48;
    arc.width = 12;
    arc.end_angle = 270;
    lv_draw_arc(layer, &arc);

    fill.color = lv_color_hex(0x22C55E);
    lv_draw_fill(layer, &fill, &(lv_area_t){.x1 = 56, .y1 = 40, .x2 = 151, .y2 = 111});
}

int main(void)
{
#ifdef NDEBUG
    static const unsigned int expected_errors = 0;
#else
    static const unsigned int expected_errors = 1;
#endif
    static unsigned int error_count;
    emp_log_set(count_error, &error_count);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 160, .height = 120}) == EMP_OK, "the test app starts");
    lv_obj_t *canvas = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(canvas);
    lv_obj_set_size(canvas, 160, 120);
    lv_obj_set_style_bg_color(canvas, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(canvas, LV_OPA_COVER, 0);
    emp_check(lv_obj_add_event_cb(canvas, draw_shapes, LV_EVENT_DRAW_MAIN_END, NULL) != NULL, "the test draws an arc");
    emp_check_image("unsupported");
    emp_check(error_count == expected_errors, "a debug build writes one error for the arc");

    (void)lv_obj_invalidate(canvas);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws the arc again");
    emp_check(error_count == expected_errors, "the next frame does not repeat the error");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
