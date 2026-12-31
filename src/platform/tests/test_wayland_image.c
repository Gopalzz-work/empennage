/* The software renderer shows its images in a Wayland window without OpenGL. .github/run-wayland.sh starts the compositor for
 * this test. */

#include "real_window.h"
#include "window_image.h"

#include <emp_internal/memory.h>
#include <emp_internal/platform.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINES_MAX = 100000 /* more than the memory map of a process has */ };

/* The name of the shared memory of a window in the memory map */
static const char image_name[] = "/memfd:empennage-window";

static emp_window_t *open_window(const char *title)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.title = title, .width = 300, .height = 200}, &window) == EMP_OK,
              "a window opens");
    return window;
}

static void close_window(emp_window_t *window)
{
    emp_check(emp_window_close(window) == EMP_OK, "a window closes");
}

static void set_color(const emp_window_t *window, uint32_t color)
{
    lv_obj_set_style_bg_color(emp_window_screen(window), lv_color_hex(color), 0);
}

static bool shows_color(const emp_window_t *window, uint32_t color)
{
    return emp_test_window_shows(window, NULL, 100, 100, color);
}

/* --- Libraries --- */

/* Returns the number of lines in the memory map of this process that contain a text. */
static unsigned int count_mapped(const char *text)
{
    FILE *file = fopen("/proc/self/maps", "r");
    emp_check(file != NULL, "the system lists the memory of the process");
    unsigned int count = 0;
    char line[512];
    for (int i = 0; file != NULL && i < LINES_MAX && fgets(line, sizeof(line), file) != NULL; i++) {
        count += strstr(line, text) != NULL ? 1U : 0U;
    }
    if (file != NULL) {
        (void)fclose(file); /* The test only read the file. */
    }
    return count;
}

static void check_libraries(void)
{
    static const char *const names[] = {"/libEGL", "/libGL", "/libOpenGL", "/libgallium", "_dri.so"};
    emp_window_t *window = open_window("Empennage libraries");
    set_color(window, 0x2040C0);
    emp_test_run_window(100);
    emp_check(shows_color(window, 0x2040C0), "the window has an image");
    emp_check(count_mapped("/libwayland-client") > 0U, "the list contains the loaded libraries");
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        const bool is_loaded = count_mapped(names[i]) > 0U;
        if (is_loaded) {
            SDL_Log("The process loaded %s.", names[i]);
        }
        emp_check(!is_loaded, "a window loads no OpenGL library");
    }
    close_window(window);
}

/* --- Memory --- */

/* Adds an address to a list if it is not there. */
static void remember_image(const uint8_t *image, const uint8_t **list, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        if (list[i] == NULL || list[i] == image) {
            list[i] = image;
            return;
        }
    }
    emp_check(false, "a window has three images or fewer");
}

static void check_memory(void)
{
    const uint8_t *images[2][3] = {{NULL}};
    emp_window_t *windows[2] = {open_window("Empennage memory 1"), open_window("Empennage memory 2")};
    emp_test_run_window(100);
    const unsigned int blocks = count_mapped(image_name);
    const uint64_t allocations = emp_own_allocation_count();
    emp_check(blocks == 2U, "each window has one block of shared memory");
    for (uint32_t i = 0; i < 40U; i++) {
        const uint32_t colors[2] = {0x100000U + i, 0x001000U + i};
        for (size_t k = 0; k < 2; k++) {
            set_color(windows[k], colors[k]);
        }
        emp_test_run_window(40);
        for (size_t k = 0; k < 2; k++) {
            int32_t width = 0;
            int32_t height = 0;
            remember_image(emp_wayland_shown_image(windows[k], &width, &height), images[k], 3);
            emp_check(shows_color(windows[k], colors[k]), "each window shows its own new image");
        }
    }
    emp_check(emp_own_allocation_count() == allocations && count_mapped(image_name) == blocks,
              "a steady frame allocates nothing");
    close_window(windows[0]);
    close_window(windows[1]);
    emp_check(count_mapped(image_name) == 0U, "a closed window has no shared memory");
}

/* --- A slow compositor --- */

/* SIGSTOP: the compositor reads no request and releases no image. */
static void signal_compositor(int signal)
{
    const long process = strtol(SDL_getenv("EMP_TEST_COMPOSITOR"), NULL, 10);
    emp_check(process > 1 && kill((pid_t)process, signal) == 0, "the compositor gets a signal");
}

/* Shows more new images than a window can keep. */
static void fill_images(const emp_window_t *window)
{
    for (uint32_t i = 0; i < 5U; i++) {
        set_color(window, 0x400000U + i);
        emp_test_run_window(40);
    }
}

static void check_slow_compositor(void)
{
    emp_window_t *window = open_window("Empennage slow");
    emp_window_t *resized = open_window("Empennage slow size");
    emp_window_t *closed = open_window("Empennage slow close");
    emp_test_run_window(100);
    signal_compositor(SIGSTOP);
    fill_images(window);
    fill_images(resized);
    fill_images(closed);
    set_color(window, 0x00FF00);
    emp_test_run_window(40);
    const bool waits = !shows_color(window, 0x00FF00);
    emp_check(emp_window_set_size(resized, 200, 150) == EMP_OK, "a window changes its size");
    emp_test_run_window(40);
    signal_compositor(SIGCONT);
    close_window(closed); /* Its last image waits. While the compositor is stopped, SDL3 cannot close a window. */
    emp_check(waits, "a new image does not change an image that the compositor reads");
    emp_test_run_window(300);
    emp_check(shows_color(window, 0x00FF00), "the last image appears without a new frame");
    emp_check(shows_color(resized, 0x400004U), "the window with the new size shows its image");
    int32_t width = 0;
    int32_t height = 0;
    emp_check(emp_wayland_shown_image(resized, &width, &height) != NULL &&
                  width == lv_display_get_horizontal_resolution(lv_obj_get_display(emp_window_screen(resized))) &&
                  height == lv_display_get_vertical_resolution(lv_obj_get_display(emp_window_screen(resized))),
              "the image has the new size");
    close_window(window);
    close_window(resized);
}

/* --- Close --- */

static void close_in_frame(lv_event_t *event)
{
    emp_window_t **window = lv_event_get_user_data(event);
    if (*window != NULL) {
        close_window(*window);
        *window = NULL;
    }
}

static void check_close_in_frame(void)
{
    emp_window_t *window = open_window("Empennage frame");
    emp_window_t *other = open_window("Empennage other");
    emp_test_run_window(100);
    emp_window_t *closing = window;
    emp_check(lv_obj_add_event_cb(emp_window_screen(window), close_in_frame, LV_EVENT_DRAW_MAIN, &closing) != NULL,
              "the screen accepts a callback");
    set_color(window, 0x0000FF);
    set_color(other, 0xFF0000);
    emp_test_run_window(100);
    emp_check(closing == NULL && emp_window_screen(window) == NULL, "the window closes while LVGL draws it");
    emp_check(shows_color(other, 0xFF0000) && count_mapped(image_name) == 1U, "the other window stays");
    close_window(other);
}

int main(void)
{
    if (SDL_getenv("EMP_TEST_COMPOSITOR") == NULL) {
        emp_check_skip("Run this test with .github/run-wayland.sh.");
        return emp_check_exit_code();
    }
    emp_test_start_window_app();
    check_libraries();
    check_memory();
    check_slow_compositor();
    check_close_in_frame();
    emp_check(emp_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
