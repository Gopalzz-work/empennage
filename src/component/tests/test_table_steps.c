/* LVGL can draw a frame in several steps, each with a small part of the display. All steps must show the same texts, also if
 * the row widgets got new content before the frame. */

#include "table_app.h"

#include <empennage/testkit.h>
#include <string.h>

enum {
    WIDTH = 320,
    HEIGHT = 200,
    STEP_ROWS = 7, /* It is not a part of the row height, thus a step ends in the middle of a text. */
    BYTES = 4
};

typedef struct picture {
    uint8_t pixels[HEIGHT * WIDTH * BYTES];
    uint32_t steps;
} picture_t;

/* LVGL aligns the buffers. */
typedef struct small_display {
    lv_display_t *display;
    LV_ATTRIBUTE_MEM_ALIGN uint8_t buffer[HEIGHT * WIDTH * BYTES + LV_DRAW_BUF_ALIGN];
    picture_t picture;
    table_app_t app;
    lv_obj_t *table;
} small_display_t;

static small_display_t in_steps;
static small_display_t in_one_step;

static void copy_area(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    picture_t *picture = lv_display_get_user_data(display);
    const size_t row_size = (size_t)lv_area_get_width(area) * BYTES;
    for (int32_t y = area->y1; y <= area->y2; y++) {
        (void)memcpy(&picture->pixels[((size_t)y * WIDTH + (size_t)area->x1) * BYTES], pixels, row_size);
        pixels += row_size;
    }
    picture->steps++;
    lv_display_flush_ready(display);
}

static void start_display(small_display_t *small, uint32_t rows)
{
    static const emp_style_t full = {.h = EMP_FULL};
    small->display = lv_display_create(WIDTH, HEIGHT);
    emp_check(small->display != NULL, "the app makes a display with LVGL");
    lv_display_set_color_format(small->display, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_user_data(small->display, &small->picture);
    lv_display_set_flush_cb(small->display, copy_area);
    lv_display_set_buffers(small->display, lv_draw_buf_align(small->buffer, LV_COLOR_FORMAT_XRGB8888), NULL,
                           rows * WIDTH * BYTES, LV_DISPLAY_RENDER_MODE_PARTIAL);
    small->table = table_app_add(lv_display_get_screen_active(small->display), &small->app, 100000, &full, NULL);
}

static bool are_equal(void)
{
    in_steps.picture.steps = 0;
    in_one_step.picture.steps = 0;
    lv_refr_now(in_steps.display);
    lv_refr_now(in_one_step.display);
    return in_steps.picture.steps > 10U && in_one_step.picture.steps == 1U &&
           memcmp(in_steps.picture.pixels, in_one_step.picture.pixels, sizeof(in_steps.picture.pixels)) == 0;
}

int main(void)
{
    static uint8_t old_pixels[sizeof(in_steps.picture.pixels)];
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    start_display(&in_steps, STEP_ROWS);
    start_display(&in_one_step, HEIGHT);
    (void)lv_obj_invalidate(lv_display_get_screen_active(in_steps.display));
    (void)lv_obj_invalidate(lv_display_get_screen_active(in_one_step.display));
    emp_check(are_equal(), "the first frame is the same");
    for (int32_t i = 1; i <= 5; i++) {
        (void)memcpy(old_pixels, in_steps.picture.pixels, sizeof(old_pixels));
        lv_obj_scroll_to_y(table_app_body(in_steps.table), i * 12345, LV_ANIM_OFF);
        lv_obj_scroll_to_y(table_app_body(in_one_step.table), i * 12345, LV_ANIM_OFF);
        emp_check(are_equal() && memcmp(old_pixels, in_steps.picture.pixels, sizeof(old_pixels)) != 0,
                  "a frame after a scroll is the same with several steps and with one step");
        emp_check(emp_table_update(in_steps.table, 90000 - (uint32_t)i) == EMP_OK &&
                      emp_table_update(in_one_step.table, 90000 - (uint32_t)i) == EMP_OK && are_equal(),
                  "a frame after an update is the same with several steps and with one step");
    }
    lv_display_delete(in_steps.display);
    lv_display_delete(in_one_step.display);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
