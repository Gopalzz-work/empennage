/* An app changes a large canvas in each frame. The renderer copies its pixels in each frame, but it makes no new Vulkan buffer. */

#include "failing_app.h"

#include <empennage/testkit.h>
#include <lvgl.h>

enum { SIZE = 720 /* pixels. The canvas has 2 MB, and small uploads share buffers of 1 MB. */ };

static uint32_t pixels[SIZE * SIZE];

static bool draw_frames(lv_obj_t *canvas, uint32_t count)
{
    bool passed = true;
    for (uint32_t i = 0; i < count && passed; i++) {
        pixels[0] = i;
        (void)lv_obj_invalidate(canvas);
        passed = emp_test_run(10) == EMP_OK;
    }
    return passed;
}

int main(void)
{
    vulkan_spy_t *spy = failing_app_start();
    if (spy == NULL) {
        return emp_check_exit_code();
    }
    const unsigned int first_buffers = spy->open_buffers;
    lv_obj_t *canvas = lv_canvas_create(emp_test_screen());
    lv_canvas_set_buffer(canvas, pixels, SIZE, SIZE, LV_COLOR_FORMAT_XRGB8888);
    lv_obj_set_ignore_layout(canvas, true);
    emp_check(draw_frames(canvas, 50), "the app draws the first frames");

    const unsigned int buffers = spy->buffers;
    const unsigned int submissions = spy->submissions;
    emp_check(draw_frames(canvas, 200), "the app draws the canvas");
    emp_check(spy->submissions >= submissions + 200U, "the GPU gets each frame");
    /* A slow GPU can use two more buffers at the same time. */
    emp_check(spy->buffers <= buffers + 2U, "a frame makes no new Vulkan buffer");

    lv_obj_t *label = lv_label_create(emp_test_screen());
    lv_obj_delete(canvas);
    for (int i = 0; i < 100; i++) {
        lv_label_set_text_fmt(label, "%d", i % 10);
        emp_check(emp_test_run(10) == EMP_OK, "the app continues without the canvas");
    }
    emp_check(spy->open_buffers <= first_buffers, "the renderer releases the large buffers");
    failing_app_stop();
    return emp_check_exit_code();
}
