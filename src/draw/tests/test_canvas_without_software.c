/* A build without the software renderer cannot draw into the memory of the app. The app continues, and a debug build reports
 * it one time. The functions of LVGL that write the pixels of a canvas directly still work. */

#include <emp_internal/log.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <string.h>

enum { WIDTH = 32, HEIGHT = 24 };

#ifdef NDEBUG
enum { REPORTS = 0 }; /* A release build does not write the message. */
#else
enum { REPORTS = 1 };
#endif

static void count_report(emp_log_level_t level, const char *message, void *user_data)
{
    unsigned int *count = user_data;
    *count += level == EMP_LOG_ERROR && strstr(message, "EMP_RENDERER_SOFTWARE") != NULL ? 1U : 0U;
}

/* Draws a box and a layer with a box. LVGL waits until nobody has a task of the canvas any more. */
static void draw(lv_obj_t *canvas)
{
    const lv_area_t full = {0, 0, WIDTH - 1, HEIGHT - 1};
    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_color = lv_color_hex(0xEF4444);
    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    lv_draw_rect(&layer, &rect, &full);
    lv_layer_t *child = lv_draw_layer_create(&layer, LV_COLOR_FORMAT_ARGB8888, &full);
    emp_check(child != NULL, "LVGL makes a layer");
    lv_draw_rect(child, &rect, &full);
    lv_draw_image_dsc_t image;
    lv_draw_image_dsc_init(&image);
    image.src = child;
    lv_draw_layer(&layer, &image, &full);
    lv_canvas_finish_layer(canvas, &layer);
}

static bool has_color(lv_obj_t *canvas, uint32_t expected)
{
    const lv_color32_t color = lv_canvas_get_px(canvas, 1, 1);
    return lv_color_eq(lv_color_make(color.red, color.green, color.blue), lv_color_hex(expected));
}

int main(void)
{
    static uint8_t pixels[WIDTH * HEIGHT * 4];
    static unsigned int report_count;
    emp_log_set(count_report, &report_count);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 64, .height = 48}) == EMP_OK, "the test app starts");
    emp_log_unwatch(NULL, NULL); /* The report is intentional, and the testkit makes it a failed check. */
    lv_obj_t *canvas = lv_canvas_create(emp_test_screen());
    lv_canvas_set_buffer(canvas, pixels, WIDTH, HEIGHT, LV_COLOR_FORMAT_XRGB8888);
    lv_canvas_fill_bg(canvas, lv_color_hex(0x3B82F6), LV_OPA_COVER);

    draw(canvas);
    draw(canvas);
    emp_check(report_count == (unsigned int)REPORTS, "a debug build names the build option one time");
    emp_check(has_color(canvas, 0x3B82F6), "the drawing changes no pixel");
    emp_check(emp_test_run(20) == EMP_OK, "the app shows the canvas");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
