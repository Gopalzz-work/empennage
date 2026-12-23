/* Two windows show their own Vulkan images. A window closes, and the app stops, while the size changes. */

#include "real_window.h"
#include "vulkan_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

enum { SETTLE_TIME = 400 /* milliseconds */ };

static void check_two_windows(const vulkan_spy_t *spy)
{
    test_window_t first;
    test_window_t second;
    emp_test_open_window(&first, "Empennage first", EMP_PRESENT_VSYNC);
    emp_test_open_window(&second, "Empennage second", EMP_PRESENT_IMMEDIATE);
    if (first.window == NULL || second.window == NULL) {
        return;
    }
    /* An X server without a compositor does not keep the image of a window below a different window. */
    emp_check(SDL_SetWindowPosition(first.system_window, 100, 100) &&
                  SDL_SetWindowPosition(second.system_window, 600, 100),
              "the windows are side by side");
    emp_test_set_color(&second, 1, 0xEC4899);
    emp_check(emp_test_shows(&first) && emp_test_shows(&second), "each window shows its own UI");
    emp_check(spy->open_swapchains == 2U, "each window has its own swapchain");

    emp_test_run_window(SETTLE_TIME);
    unsigned int presents = spy->presents;
    unsigned int submissions = spy->submissions;
    emp_test_set_color(&first, 0, 0x14B8A6);
    emp_test_run_window(100);
    /* If the image of the window is not free in time, a second submission copies the frame to it. */
    emp_check(spy->presents == presents + 1U && spy->submissions - submissions <= 2U,
              "a change in one window draws only this window");
    for (int i = 0; i < 10; i++) {
        emp_test_set_color(&first, i % TEST_BOX_COUNT, 0x101010U * (uint32_t)(i + 1));
        emp_test_set_color(&second, (i + 1) % TEST_BOX_COUNT, 0x080C10U * (uint32_t)(i + 1));
        emp_test_run_window(20);
    }
    emp_check(emp_test_shows(&first) && emp_test_shows(&second), "both windows show changes at the same time");

    emp_test_run_window(SETTLE_TIME);
    presents = spy->presents;
    submissions = spy->submissions;
    emp_test_run_window(1000);
    emp_check(spy->presents == presents && spy->submissions == submissions, "two idle windows submit no frame");

    emp_check(emp_window_set_size(second.window, 400, 300) == EMP_OK && emp_test_has_size(&second, 400, 300),
              "one window changes its size");
    emp_check(emp_test_shows(&second) && emp_test_shows(&first), "both windows are correct after the change of the size");
    emp_check(emp_window_close(first.window) == EMP_OK, "the first window closes");
    emp_test_set_color(&second, 2, 0x3B82F6);
    emp_check(emp_test_shows(&second), "the second window continues");
    emp_check(spy->open_swapchains == 1U, "the closed window has no swapchain");
    emp_check(emp_window_close(second.window) == EMP_OK, "the second window closes");
}

/* --- Changes of the size --- */

/* The user changes the size, and the app did not get the event yet. */
static void change_size(const test_window_t *window, int width, int height)
{
    int new_width = 0;
    int new_height = 0;
    bool changed = SDL_SetWindowSize(window->system_window, width, height);
    for (int i = 0; i < 40 && changed && (new_width != width || new_height != height); i++) {
        SDL_Delay(i == 0 ? 0 : 50);
        SDL_PumpEvents();
        changed = SDL_GetWindowSize(window->system_window, &new_width, &new_height);
    }
    emp_check(changed && new_width == width && new_height == height, "the user changes the size");
}

/* While the user moves the edge of a window, Windows does not return to the event loop. SDL3 then sends this event, and the
 * app draws before SDL_PushEvent returns. */
static void draw_live(const test_window_t *window)
{
    SDL_Event event = {
        .window = {.type = SDL_EVENT_WINDOW_EXPOSED, .windowID = SDL_GetWindowID(window->system_window), .data1 = 1},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
}

typedef struct closer {
    const vulkan_spy_t *spy;
    emp_window_t *window;
    unsigned int presents; /* the images before the request to close */
    bool closes;
} closer_t;

static void close_at_new_size(lv_event_t *event)
{
    closer_t *closer = lv_event_get_user_data(event);
    if (!closer->closes) {
        closer->closes = true;
        closer->presents = closer->spy->presents;
        emp_check(emp_window_close(closer->window) == EMP_OK, "a callback closes the window");
    }
}

/* The window exists until the end of the callback, and the app can draw a frame until then. */
static void check_close_in_resize(const vulkan_spy_t *spy)
{
    test_window_t window;
    emp_test_open_window(&window, "Empennage close", EMP_PRESENT_VSYNC);
    if (window.window == NULL) {
        return;
    }
    emp_check(emp_test_shows(&window), "the window shows the widgets");
    for (int i = 0; i < 5; i++) {
        change_size(&window, 330 + i * 10, 250 + i * 10);
        draw_live(&window);
    }
    emp_check(emp_test_shows(&window), "the window shows the UI while the user changes the size");

    closer_t closer = {.spy = spy, .window = window.window};
    emp_check(lv_display_add_event_cb(window.display, close_at_new_size, LV_EVENT_RESOLUTION_CHANGED, &closer) != NULL,
              "the display accepts a callback");
    change_size(&window, 300, 200);
    draw_live(&window);
    emp_check(closer.closes, "the callback of the new size runs");
    emp_check(spy->presents > closer.presents, "the closing window can still show a frame");
    emp_check(emp_run() == EMP_OK, "emp_run ends when the last window closes");
    emp_check(emp_window_screen(window.window) == NULL && spy->open_swapchains == 0U, "the window is closed");
}

/* The caller stops the app after this function. The surface then has a different size from the swapchain. */
static void leave_in_resize(vulkan_spy_t *spy, bool draws)
{
    test_window_t window;
    emp_test_open_window(&window, "Empennage stop", EMP_PRESENT_VSYNC);
    if (window.window == NULL) {
        return;
    }
    emp_check(emp_test_shows(&window), "the window shows the widgets");
    change_size(&window, 400, 300);
    if (draws) {
        spy->present = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_DATE_KHR, 1};
        draw_live(&window);
        emp_check(spy->present.count == 0U, "the window refuses the last image");
    }
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    for (int i = 0; i < 2; i++) {
        vulkan_spy_t *spy = emp_test_start_vulkan_app();
        if (spy == NULL) {
            return emp_check_exit_code();
        }
        if (i == 0) {
            check_two_windows(spy);
            check_close_in_resize(spy);
        }
        leave_in_resize(spy, i == 0);
        emp_test_stop_vulkan_app();
    }
    return emp_check_exit_code();
}
