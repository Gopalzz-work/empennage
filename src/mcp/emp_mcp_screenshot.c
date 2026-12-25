#include "mcp_private.h"

#include <emp_internal/inspector.h>
#include <emp_internal/memory.h>
#include <emp_internal/platform.h>
#include <emp_internal/png_file.h>
#include <empennage/display.h>

enum { SIDE_MAX = 1600 }; /* pixels. A larger image costs the agent more and shows not more. */

void emp_mcp_get_screenshot(emp_mcp_call_t *call)
{
    const lv_obj_t *widget = emp_mcp_read_widget(call, "widget");
    if (call->answer->error[0] != '\0') {
        return;
    }
    lv_display_t *display = widget != NULL ? lv_obj_get_display(widget) : lv_display_get_default();
    const emp_render_driver_t *renderer = emp_platform_renderer();
    if (display == NULL || renderer == NULL) {
        (void)emp_mcp_fail(call, "The app has no window.");
        return;
    }
    int32_t width = lv_display_get_horizontal_resolution(display);
    int32_t height = lv_display_get_vertical_resolution(display);
    const float logical_width = (float)width / emp_display_scale(display);
    const size_t size = (size_t)width * (size_t)height * 4U;
    uint8_t *pixels = emp_alloc(size);
    if (pixels == NULL) {
        (void)emp_mcp_fail(call, "There is no memory for the image.");
        return;
    }
    emp_inspector_set_hidden(true);
    lv_refr_now(display);
    emp_result_t result = renderer->read_frame(display, pixels, size);
    emp_inspector_set_hidden(false);
    if (result == EMP_OK) {
        result = emp_png_encode(pixels, &width, &height, SIDE_MAX, &call->answer->png, &call->answer->png_size);
    }
    emp_free(pixels);
    if (result != EMP_OK) {
        (void)emp_mcp_fail(call, "The app cannot make the image: %s", emp_result_text(result));
        return;
    }
    emp_json_write_object(&call->answer->json);
    emp_json_write_key(&call->answer->json, "width");
    emp_json_write_number(&call->answer->json, width);
    emp_json_write_key(&call->answer->json, "height");
    emp_json_write_number(&call->answer->json, height);
    emp_json_write_key(&call->answer->json, "pixels_for_each_logical_pixel");
    emp_json_write_number(&call->answer->json, (double)((float)width / logical_width));
    emp_json_write_object_end(&call->answer->json);
}
