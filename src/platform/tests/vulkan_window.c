#include "vulkan_window.h"
#include "real_window.h"
#include "system_user.h"

#include <emp_internal/render_driver.h>
#include <emp_internal/vulkan_surface.h>
#include <empennage/display.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <SDL3/SDL.h>

#include <stdlib.h>

enum { TRIES = 40, TRY_TIME = 50 /* milliseconds */ };

static vulkan_spy_t *spy;
static unsigned int log_counts[EMP_LOG_ERROR + 1];

static void check_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    log_counts[level]++;
    if (level >= EMP_LOG_WARNING) {
        SDL_Log("%s", message);
    }
    if (SDL_strncmp(message, EMP_VALIDATION_PREFIX, sizeof(EMP_VALIDATION_PREFIX) - 1U) == 0) {
        emp_check(false, message);
    }
}

unsigned int emp_test_log_count(emp_log_level_t level)
{
    return log_counts[level];
}

vulkan_spy_t *emp_test_load_vulkan_spy(void)
{
    const char *path = getenv("EMP_TEST_VULKAN_SPY");
    emp_check(path != NULL, "CTest gives the path of the Vulkan library for tests");
    SDL_SharedObject *library = path != NULL ? SDL_LoadObject(path) : NULL;
    const vulkan_spy_fn_t get_spy =
        library != NULL ? (vulkan_spy_fn_t)SDL_LoadFunction(library, "emp_test_vulkan_spy") : NULL;
    emp_check(get_spy != NULL, "the Vulkan library for tests loads");
    if (get_spy == NULL) {
        return NULL;
    }
    spy = get_spy();
    *spy = (vulkan_spy_t){0};
    SDL_memset(log_counts, 0, sizeof(log_counts));
    /* emp_stop also removes the hints. */
    emp_check(SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, path) && SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0"),
              "SDL3 accepts the hints");
#if defined(__linux__)
    emp_check(SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11"), "SDL3 accepts the hint for X11");
#endif
    emp_log_set(check_message, NULL);
    return spy;
}

vulkan_spy_t *emp_test_start_vulkan_app(void)
{
    if (emp_test_load_vulkan_spy() == NULL) {
        return NULL;
    }
    emp_vulkan_accept_cpu(true); /* The computers of CI have no GPU. */
    const emp_result_t result =
        emp_start(&(emp_config_t){.renderer = EMP_RENDERER_VULKAN, .vulkan_validation = true});
    emp_check(result == EMP_OK, "the app starts with Vulkan");
    return result == EMP_OK ? spy : NULL;
}

void emp_test_stop_vulkan_app(void)
{
    system_user_stop();
    emp_check(emp_stop() == EMP_OK, "the app stops");
    emp_vulkan_accept_cpu(false);
    emp_check(SDL_WasInit(0) == 0U, "SDL3 does not run after the stop");
    emp_check(spy->open_swapchains == 0U, "no swapchain is left");
    emp_log_set(NULL, NULL);
}

/* --- Window --- */

/* The new window of the system is the one with the title. */
static SDL_Window *find_system_window(const char *title)
{
    int count = 0;
    SDL_Window *found = NULL;
    SDL_Window **windows = SDL_GetWindows(&count);
    for (int i = 0; windows != NULL && i < count; i++) {
        found = SDL_strcmp(SDL_GetWindowTitle(windows[i]), title) == 0 ? windows[i] : found;
    }
    SDL_free(windows);
    return found;
}

void emp_test_open_window(test_window_t *window, const char *title, emp_present_mode_t mode)
{
    *window = (test_window_t){.colors = {0xEF4444, 0x22C55E, 0xF59E0B}};
    const emp_window_desc_t desc = {.title = title, .width = 320, .height = 240, .present_mode = mode};
    emp_check(emp_window_open(&desc, &window->window) == EMP_OK, "a window opens");
    lv_obj_t *screen = emp_window_screen(window->window);
    if (screen == NULL) {
        return;
    }
    window->system_window = find_system_window(title);
    window->display = lv_obj_get_display(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(TEST_BACKGROUND), 0);
    for (int i = 0; i < TEST_BOX_COUNT; i++) {
        lv_obj_t *box = lv_obj_create(screen);
        lv_obj_remove_style_all(box);
        lv_obj_set_pos(box, 5 + i * 60, 5 + i * 60);
        lv_obj_set_size(box, TEST_BOX_SIZE, TEST_BOX_SIZE);
        lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(box, lv_color_hex(window->colors[i]), 0);
        window->boxes[i] = box;
    }
}

void emp_test_set_color(test_window_t *window, int box, uint32_t color)
{
    window->colors[box] = color;
    lv_obj_set_style_bg_color(window->boxes[box], lv_color_hex(color), 0);
}

/* The two corners of a box, and the pixel after its end */
enum { BOX_PIXELS = 3, PIXEL_COUNT = TEST_BOX_COUNT * BOX_PIXELS + 1 };

static bool look(const test_window_t *window, bool log_difference)
{
    system_pixel_t expected[PIXEL_COUNT];
    for (int i = 0; i < TEST_BOX_COUNT; i++) {
        const int start = 5 + i * 60;
        const int end = start + TEST_BOX_SIZE;
        expected[i * BOX_PIXELS] = (system_pixel_t){start, start, window->colors[i]};
        expected[i * BOX_PIXELS + 1] = (system_pixel_t){end - 1, end - 1, window->colors[i]};
        expected[i * BOX_PIXELS + 2] = (system_pixel_t){end, end, TEST_BACKGROUND};
    }
    expected[PIXEL_COUNT - 1] = (system_pixel_t){lv_display_get_horizontal_resolution(window->display) - 1,
                                                 lv_display_get_vertical_resolution(window->display) - 1,
                                                 TEST_BACKGROUND};
    system_pixel_t seen[PIXEL_COUNT];
    SDL_memcpy(seen, expected, sizeof(seen));
    if (!system_user_sees(window->system_window, seen, PIXEL_COUNT)) {
        return false;
    }
    for (int i = 0; i < PIXEL_COUNT; i++) {
        if (seen[i].color != expected[i].color) {
            if (log_difference) {
                SDL_Log("The pixel (%d, %d) has the color 0x%06X, not 0x%06X.", seen[i].x, seen[i].y,
                        (unsigned int)seen[i].color, (unsigned int)expected[i].color);
            }
            return false;
        }
    }
    return true;
}

bool emp_test_shows_now(const test_window_t *window)
{
    return look(window, true);
}

bool emp_test_shows(const test_window_t *window)
{
    for (int i = 0; i < TRIES; i++) {
        if (look(window, false)) {
            return true;
        }
        emp_test_run_window(TRY_TIME);
    }
    return look(window, true);
}

bool emp_test_has_size(const test_window_t *window, int width, int height)
{
    for (int i = 0; i < TRIES; i++) {
        const float scale = emp_display_scale(window->display);
        const int32_t display_width = lv_display_get_horizontal_resolution(window->display);
        const int32_t display_height = lv_display_get_vertical_resolution(window->display);
        int system_width = 0;
        int system_height = 0;
        if (SDL_GetWindowSizeInPixels(window->system_window, &system_width, &system_height) &&
            system_width == display_width && system_height == display_height &&
            display_width == (int32_t)SDL_roundf((float)width * scale) &&
            display_height == (int32_t)SDL_roundf((float)height * scale)) {
            return true;
        }
        emp_test_run_window(TRY_TIME);
    }
    return false;
}
