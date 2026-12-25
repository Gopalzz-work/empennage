/* The screenshot is equal to the frame, and the inspector is not on it. */

#include "agent.h"

#include <emp_internal/memory.h>
#include <emp_internal/png_file.h>
#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

/* Reads the image of the last answer. */
static frame_t read_image(const char *path, int32_t *width, int32_t *height)
{
    frame_t frame = {0};
    const emp_mcp_answer_t *answer = agent_answer();
    FILE *file = answer->png != NULL ? fopen(path, "wb") : NULL;
    if (file != NULL) {
        const bool is_written = fwrite(answer->png, 1, answer->png_size, file) == answer->png_size;
        emp_check(fclose(file) == 0 && is_written, "the test writes the image");
        emp_check(emp_png_read(path, &frame.pixels, width, height) == EMP_OK, "the image is a correct PNG file");
        (void)remove(path);
        frame.size = (size_t)*width * (size_t)*height * 4U;
    }
    return frame;
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 400, .height = 300}) == EMP_OK, "the test app starts");
    lv_obj_t *button = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Save"});
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
    frame_t expected = frame_take();
    emp_check(emp_test_key(EMP_KEY_F12, 0) == EMP_OK && emp_test_click(button) == EMP_OK, "the developer selects a widget");
    frame_t with_panel = frame_take();
    emp_check(!frame_is_equal(&expected, &with_panel), "the panel is on the frame");

    int32_t width = 0;
    int32_t height = 0;
    emp_check(agent_call("get_screenshot", "{}") && agent_has("{'width':400,'height':300,'pixels_for_each_logical_pixel':1}"),
              "the agent gets an image");
    frame_t image = read_image("mcp_screenshot.png", &width, &height);
    emp_check(width == 400 && height == 300 && frame_is_equal(&expected, &image), "the panel is not on the image");
    frame_t after = frame_take();
    emp_check(frame_is_equal(&with_panel, &after), "the panel is visible again");
    emp_check(agent_call("get_selected_widget", "{}"), "the selection stays");
    frame_release(&image);

    emp_check(emp_test_key(EMP_KEY_F12, 0) == EMP_OK && emp_test_resize(3200, 100) == EMP_OK &&
                  agent_call("get_screenshot", "{}") &&
                  agent_has("{'width':1600,'height':50,'pixels_for_each_logical_pixel':0.5}"),
              "the agent gets an image of a wide window, and its size");
    image = read_image("mcp_screenshot.png", &width, &height);
    emp_check(width == 1600 && height == 50, "a wide image becomes smaller and keeps its proportions");
    frame_release(&image);
    frame_release(&expected);
    frame_release(&with_panel);
    frame_release(&after);
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
