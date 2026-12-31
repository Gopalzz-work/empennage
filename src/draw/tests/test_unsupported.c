/* The Vulkan renderer reports a draw task that it cannot draw, and it does not use the CPU to draw it. The testkit makes
 * the report a failed check. This failure is intentional, thus main compares the exit codes itself. */

#include <emp_internal/log.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef NDEBUG
enum { REPORTS = 0 }; /* A release build does not write the message. */
#else
enum { REPORTS = 2 };
#endif

static void count_error(emp_log_level_t level, const char *message, void *user_data)
{
    (void)message;
    unsigned int *count = user_data;
    *count += level == EMP_LOG_ERROR ? 1U : 0U;
}

/* A box with a round gradient and a box with three colors between two other boxes. The two must be missing, and the last box must be
 * there. */
static void draw_shapes(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_draw_fill_dsc_t fill;
    lv_draw_fill_dsc_init(&fill);
    fill.color = lv_color_hex(0x3B82F6);
    lv_draw_fill(layer, &fill, &(lv_area_t){.x1 = 8, .y1 = 8, .x2 = 71, .y2 = 71});

    lv_draw_fill_dsc_t round_gradient = fill;
    round_gradient.grad.dir = LV_GRAD_DIR_RADIAL;
    lv_draw_fill(layer, &round_gradient, &(lv_area_t){.x1 = 32, .y1 = 12, .x2 = 127, .y2 = 107});

    lv_draw_fill_dsc_t many_colors = fill;
    many_colors.grad.dir = LV_GRAD_DIR_VER;
    many_colors.grad.stops_count = 3;
    lv_draw_fill(layer, &many_colors, &(lv_area_t){.x1 = 80, .y1 = 0, .x2 = 100, .y2 = 119});
    lv_draw_fill(layer, &many_colors, &(lv_area_t){.x1 = 110, .y1 = 0, .x2 = 120, .y2 = 119});

    fill.color = lv_color_hex(0x22C55E);
    lv_draw_fill(layer, &fill, &(lv_area_t){.x1 = 56, .y1 = 40, .x2 = 151, .y2 = 111});
}

static lv_obj_t *add_canvas(void)
{
    lv_obj_t *canvas = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(canvas);
    lv_obj_set_size(canvas, 160, 120);
    lv_obj_set_style_bg_color(canvas, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(canvas, LV_OPA_COVER, 0);
    emp_check(lv_obj_add_event_cb(canvas, draw_shapes, LV_EVENT_DRAW_MAIN_END, NULL) != NULL, "the test draws the boxes");
    return canvas;
}

/* The testkit does not see the messages of this app, thus each other failed check stays visible. */
static void check_drawing(void)
{
    static unsigned int error_count;
    emp_log_set(count_error, &error_count);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 160, .height = 120}) == EMP_OK, "the test app starts");
    emp_log_unwatch(NULL, NULL);
    lv_obj_t *canvas = add_canvas();
    emp_check_image("unsupported");
    emp_check(error_count == (unsigned int)REPORTS, "a debug build writes one error for each reason");

    (void)lv_obj_invalidate(canvas);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws the boxes again");
    emp_check(error_count == (unsigned int)REPORTS, "the next frame does not repeat the errors");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
}

/* Returns true if the report is a failed check in a debug build. */
static bool report_fails(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 160, .height = 120}) == EMP_OK, "the next app starts");
    (void)add_canvas();
    const bool passed_before = emp_check_exit_code() == EXIT_SUCCESS;
    const bool draws = emp_test_run(0) == EMP_OK;
    const int expected = REPORTS > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
    const bool correct = emp_check_exit_code() == expected;
    if (!correct) {
        (void)fprintf(stderr, "FAILED: a draw task that is not supported is a failed check\n");
    }
    return emp_test_stop() == EMP_OK && passed_before && draws && correct;
}

int main(void)
{
    check_drawing();
    return report_fails() ? EXIT_SUCCESS : EXIT_FAILURE;
}
