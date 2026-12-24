/* A Vulkan window shows components as the software renderer draws them. The test compares the image that the window system
 * has with the golden image of the software renderer. */

#include "real_window.h"
#include "system_user.h"
#include "vulkan_window.h"

#include <emp_internal/input.h>
#include <emp_internal/memory.h>
#include <emp_internal/png_file.h>
#include <empennage/display.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stdlib.h>

enum {
    WIDTH = 240,
    HEIGHT = 160,
    ANIMATION_TIME = 500, /* milliseconds */
    /* docs/renderers.md lists the differences: 4 or less, but up to 82 at a curved edge. The golden image and the driver
     * of the GPU can each add 2. */
    SMALL_DIFFERENCE = 8,
    EDGE_DIFFERENCE_MAX = 86,
    EDGE_PIXELS_MAX = WIDTH * HEIGHT / 100
};

static void make_scene(lv_obj_t *screen)
{
    static const emp_style_t column = {.flow = EMP_COLUMN, .gap = 4, .pad = 5};
    static const emp_style_t wide = {.w = 40};
    emp_check(emp_style_apply(screen, &column) == EMP_OK, "the screen gets a style");
    emp_check(emp_button_create(screen, &(emp_button_desc_t){.text = "Save"}) != NULL, "a button is there");
    emp_check(emp_checkbox_create(screen, &(emp_checkbox_desc_t){.text = "Send a report", .checked = true}) != NULL,
              "a checkbox is there");
    emp_check(emp_slider_create(screen, &(emp_slider_desc_t){.value = 40, .accessible_name = "Volume", .style = &wide}) !=
                  NULL,
              "a slider is there");
}

/* Makes the golden image, or proves that it is correct. */
static void check_software(void)
{
    const emp_test_desc_t desc = {.width = WIDTH, .height = HEIGHT, .config.renderer = EMP_RENDERER_SOFTWARE};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    make_scene(emp_test_screen());
    emp_check(emp_test_run(ANIMATION_TIME) == EMP_OK, "the app runs");
    emp_check_image("vulkan_components");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

static uint8_t *read_golden(void)
{
    const char *folder = getenv("EMP_TEST_GOLDEN_DIR");
    char path[1024] = "";
    (void)SDL_snprintf(path, sizeof(path), "%s/software/vulkan_components.png", folder != NULL ? folder : "golden");
    uint8_t *pixels = NULL;
    int32_t width = 0;
    int32_t height = 0;
    const emp_result_t result = emp_png_read(path, &pixels, &width, &height);
    const bool valid = result == EMP_OK && width == WIDTH && height == HEIGHT;
    emp_check(valid, "the golden image of the software renderer exists");
    if (!valid) {
        emp_free(pixels);
        return NULL;
    }
    return pixels;
}

/* Returns the largest difference of the three colors. */
static int compare_pixel(uint32_t seen, const uint8_t *expected)
{
    int largest = 0;
    for (int i = 0; i < 3; i++) {
        const int color = (int)(seen >> (16U - (uint32_t)i * 8U) & 0xFFU);
        const int difference = SDL_abs(color - (int)expected[i]);
        largest = difference > largest ? difference : largest;
    }
    return largest;
}

static void compare_window(const test_window_t *window, const uint8_t *golden)
{
    static system_pixel_t seen[WIDTH * HEIGHT];
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        seen[i] = (system_pixel_t){.x = i % WIDTH, .y = i / WIDTH};
    }
    emp_check(system_user_sees(window->system_window, seen, WIDTH * HEIGHT), "the test reads the image of the window");
    int largest = 0;
    int edge_pixels = 0;
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        const int difference = compare_pixel(seen[i].color, &golden[i * 4]);
        largest = difference > largest ? difference : largest;
        edge_pixels += difference > SMALL_DIFFERENCE ? 1 : 0;
    }
    SDL_Log("The largest difference is %d. %d pixels have a difference of more than %d.", largest, edge_pixels,
            (int)SMALL_DIFFERENCE);
    emp_check(largest <= EDGE_DIFFERENCE_MAX, "each pixel of the window is similar to the golden image");
    emp_check(edge_pixels <= EDGE_PIXELS_MAX, "only pixels at curved edges are different");
}

static void check_window(const uint8_t *golden)
{
    test_window_t window = {0};
    const emp_window_desc_t desc = {.title = "Empennage components", .width = WIDTH, .height = HEIGHT};
    emp_check(emp_window_open(&desc, &window.window) == EMP_OK, "a window opens");
    if (window.window == NULL) {
        return;
    }
    window.system_window = emp_test_system_window();
    window.display = lv_obj_get_display(emp_window_screen(window.window));
    if (emp_display_scale(window.display) != 1.0f) {
        emp_check(getenv("CI") == NULL, "the monitor in CI has a scale of 1");
        emp_check_skip("The golden image has a scale of 1, but the monitor has a different scale.");
        return;
    }
    make_scene(emp_window_screen(window.window));
    /* The golden image has grayscale text, but the monitor can have subpixel text. */
    const emp_input_t input = {.kind = EMP_INPUT_PIXEL_ORDER, .pixel_order = EMP_SUBPIXEL_OFF};
    emp_check(emp_window_input(window.window, &input) == EMP_OK, "the window accepts the order");
    /* The mouse of the user can be above the window. */
    SDL_Event leave = {
        .window = {.type = SDL_EVENT_WINDOW_MOUSE_LEAVE, .windowID = SDL_GetWindowID(window.system_window)},
    };
    emp_test_run_window(100);
    emp_check(SDL_PushEvent(&leave), "SDL3 accepts an event");
    emp_test_run_window(ANIMATION_TIME);
    compare_window(&window, golden);
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    check_software();
    uint8_t *golden = read_golden();
    if (golden != NULL && emp_test_start_vulkan_app() != NULL) {
        check_window(golden);
        emp_test_stop_vulkan_app();
    }
    emp_free(golden);
    return emp_check_exit_code();
}
