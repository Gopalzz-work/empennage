#include "failing_app.h"

#include <emp_internal/platform.h>
#include <emp_internal/render_driver.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <string.h>

static vulkan_spy_t *spy;
static uint8_t first_frame[FRAME_SIZE];
static lv_obj_t *label;

vulkan_spy_t *failing_app_start(void)
{
    static const emp_style_t page = {.flow = EMP_COLUMN, .gap = 2, .pad = 3, .bg = EMP_BACKGROUND};
    spy = emp_test_open_vulkan_spy();
    if (spy == NULL ||
        emp_test_start(&(emp_test_desc_t){.width = FAILING_APP_WIDTH, .height = FAILING_APP_HEIGHT}) != EMP_OK) {
        emp_check(false, "the test app starts");
        return NULL;
    }
    emp_check(emp_style_apply(emp_test_screen(), &page) == EMP_OK, "the screen accepts the style");
    label = emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "Altitude"});
    (void)emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Save"});
    emp_check(emp_test_run(100) == EMP_OK && failing_app_capture(first_frame), "the renderer has a frame");
    return spy;
}

void failing_app_stop(void)
{
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(spy->open_instances == 0U && spy->open_devices == 0U, "no Vulkan object is left");
}

void failing_app_set_text(const char *text)
{
    emp_check(emp_label_set_text(label, text) == EMP_OK, "the app changes a text");
}

bool failing_app_capture(uint8_t *pixels)
{
    return emp_platform_renderer()->read_frame(lv_obj_get_display(emp_test_screen()), pixels, FRAME_SIZE) == EMP_OK;
}

bool failing_app_shows_ui(void)
{
    static uint8_t frame[FRAME_SIZE];
    return failing_app_capture(frame) && memcmp(frame, first_frame, FRAME_SIZE) == 0;
}

void failing_app_fail_first_try(void)
{
    spy->no_devices = true;
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(20) == EMP_OK, "the app continues after the first try");
    emp_check(spy->open_devices == 0U, "Vulkan does not run");
    spy->no_devices = false;
}
