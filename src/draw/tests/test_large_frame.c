/* Frames with more boxes than the first instance buffer can contain. docs/modules.md describes the two limits. */

#include <emp_internal/gpu.h>
#include <empennage/log.h>
#include <empennage/renderer.h>
#include <empennage/testkit.h>
#include <lvgl.h>

enum {
    WIDTH = 320,
    HEIGHT = 240,
    STEP = 2,                                                /* pixels from one box to the next box */
    LARGE_COUNT = (WIDTH / STEP) * (HEIGHT / STEP),          /* 19,200 boxes need more than 1 MB. */
    TOO_LARGE_COUNT = 120000                                 /* These boxes need more than 8 MB. */
};

typedef struct content {
    int32_t box_count;
    unsigned int error_count;
} content_t;

static void count_error(emp_log_level_t level, const char *message, void *user_data)
{
    (void)message;
    content_t *content = user_data;
    content->error_count += level == EMP_LOG_ERROR ? 1U : 0U;
}

/* Each box covers a part of the last box in its row and of the boxes in the row above. Thus each pixel shows the box that
 * must be there, and the image is different if one box is missing or has the wrong place in the order. */
static void draw_boxes(lv_event_t *event)
{
    const content_t *content = lv_event_get_user_data(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_draw_fill_dsc_t fill;
    lv_draw_fill_dsc_init(&fill);
    for (int32_t i = 0; i < content->box_count; i++) {
        const int32_t cell = i % LARGE_COUNT;
        const int32_t x = cell % (WIDTH / STEP) * STEP;
        const int32_t y = cell / (WIDTH / STEP) * STEP;
        const lv_area_t area = {.x1 = x, .y1 = y, .x2 = x + 3 * STEP - 1, .y2 = y + 2 * STEP - 1};
        fill.color = lv_color_make((uint8_t)(i % 7 * 36), (uint8_t)(i % 11 * 23), (uint8_t)(i / 100));
        lv_draw_fill(layer, &fill, &area);
    }
}

static void draw_frame(lv_obj_t *canvas, content_t *content, int32_t box_count)
{
    content->box_count = box_count;
    (void)lv_obj_invalidate(canvas);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
}

static void check_steady(lv_obj_t *canvas, content_t *content)
{
    draw_frame(canvas, content, LARGE_COUNT); /* Two frames can be active at the same time, and each has its memory. */
    const uint32_t gpu_allocations = emp_gpu_allocation_count();
    const uint64_t allocations = emp_test_own_allocation_count();
    for (int i = 0; i < 5; i++) {
        draw_frame(canvas, content, LARGE_COUNT);
    }
    emp_check(emp_gpu_allocation_count() == gpu_allocations, "equal large frames allocate no Vulkan memory");
    emp_check(emp_test_own_allocation_count() == allocations, "equal large frames allocate no memory in Empennage");
}

static void check_limit(lv_obj_t *canvas, content_t *content)
{
    emp_renderer_info_t info = {0};
    emp_check(emp_renderer_info(&info) == EMP_OK, "the renderer is active");
    const bool is_vulkan = info.renderer == EMP_RENDERER_VULKAN;
    draw_frame(canvas, content, TOO_LARGE_COUNT);
    emp_check(content->error_count == (is_vulkan ? 1U : 0U), "a frame with missing boxes gives one error");
    content->error_count = 0;
    draw_frame(canvas, content, 1);
    emp_check_image("large_frame_next");
    emp_check(content->error_count == 0U, "the next frame gives no error");
}

int main(void)
{
    static content_t content;
    emp_log_set(count_error, &content);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    lv_obj_t *canvas = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(canvas);
    lv_obj_set_size(canvas, WIDTH, HEIGHT);
    lv_obj_set_style_bg_color(canvas, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(canvas, LV_OPA_COVER, 0);
    emp_check(lv_obj_add_event_cb(canvas, draw_boxes, LV_EVENT_DRAW_MAIN_END, &content) != NULL,
              "the test draws the boxes");

    content.box_count = LARGE_COUNT;
    emp_check_image("large_frame");
    emp_check(content.error_count == 0U, "all boxes of a large frame are visible");
    check_steady(canvas, &content);
    check_limit(canvas, &content);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
