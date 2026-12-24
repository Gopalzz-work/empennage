/* The system does not give an image to the window in time, the swapchain does not match the window, or the GPU does not have
 * a function. The Vulkan library for tests returns these results. The app continues, and the window shows the last image. */

#include "real_window.h"
#include "vulkan_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

enum {
    SETTLE_TIME = 400, /* milliseconds. The window draws all changes, also after one more try. */
    /* The app looks at a hidden window each 250 ms. The first try can only ask for an image, and the second one shows it. */
    SHOW_AGAIN_TIME = 800 /* milliseconds */
};

static const uint32_t test_colors[] = {0xA855F7, 0x3B82F6, 0xF97316, 0x14B8A6, 0xEC4899};

/* Changes a box to a color that no other step used for it. */
static void change(test_window_t *window)
{
    static unsigned int count;
    emp_test_set_color(window, (int)(count % TEST_BOX_COUNT), test_colors[count % 5U]);
    count++;
}

static void run_changes(test_window_t *window, int frames)
{
    for (int i = 0; i < frames; i++) {
        change(window);
        emp_test_run_window(30);
    }
}

/* --- Results of the swapchain --- */

static void check_out_of_date(vulkan_spy_t *spy, test_window_t *window)
{
    unsigned int swapchains = spy->swapchains;
    spy->acquire = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_DATE_KHR, 1};
    change(window);
    emp_test_run_window(100);
    emp_check(emp_test_shows_now(window), "the same frame uses a new swapchain if the old one is out of date");
    emp_check(spy->swapchains == swapchains + 1U, "the window gets one new swapchain");

    emp_test_run_window(SETTLE_TIME);
    swapchains = spy->swapchains;
    spy->present = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_DATE_KHR, 1};
    change(window);
    emp_test_run_window(SETTLE_TIME);
    emp_check(emp_test_shows_now(window), "the app shows the image again if the window refused it");
    emp_check(spy->swapchains == swapchains + 1U, "the window gets one new swapchain after the refused image");

    /* For example, the user moves the edge of the window all the time. */
    spy->acquire = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_DATE_KHR, UINT32_MAX};
    run_changes(window, 5);
    spy->acquire.count = 0;
    emp_test_run_window(SETTLE_TIME);
    emp_check(emp_test_shows_now(window), "the window shows the last change after many swapchains");
    emp_check(spy->open_swapchains == 1U, "the old swapchains do not exist");
}

static void check_suboptimal(vulkan_spy_t *spy, test_window_t *window)
{
    emp_test_run_window(SETTLE_TIME);
    const unsigned int swapchains = spy->swapchains;
    const unsigned int presents = spy->presents;
    spy->acquire = (vulkan_spy_fault_t){VK_SUBOPTIMAL_KHR, UINT32_MAX};
    spy->present = (vulkan_spy_fault_t){VK_SUBOPTIMAL_KHR, UINT32_MAX};
    run_changes(window, 5);
    emp_test_run_window(SETTLE_TIME);
    emp_check(spy->presents == presents + 5U, "a suboptimal swapchain shows each frame one time");
    emp_check(spy->swapchains == swapchains, "a suboptimal swapchain of the correct size stays");
    emp_check(emp_test_shows_now(window), "a suboptimal swapchain shows the correct image");
    spy->acquire.count = 0;
    spy->present.count = 0;
    emp_test_run_window(SETTLE_TIME);
}

/* --- Hidden window --- */

typedef struct button {
    unsigned int clicks;
} button_t;

static void count_click(lv_event_t *event)
{
    button_t *button = lv_event_get_user_data(event);
    button->clicks++;
}

static void push_click(const test_window_t *window)
{
    SDL_Event event = {
        .button = {.type = SDL_EVENT_MOUSE_BUTTON_DOWN,
                   .windowID = SDL_GetWindowID(window->system_window),
                   .button = SDL_BUTTON_LEFT,
                   .down = true,
                   .x = 10,
                   .y = 10},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.down = false;
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
}

/* Some systems do not tell the app that a window is hidden. They only give no image to it. */
static void check_blocked(vulkan_spy_t *spy, test_window_t *window)
{
    enum { CLICKS = 20 };
    button_t button = {0};
    emp_check(lv_obj_add_event_cb(window->boxes[0], count_click, LV_EVENT_CLICKED, &button) != NULL,
              "the box accepts a callback");
    emp_test_run_window(SETTLE_TIME);
    const unsigned int presents = spy->presents;
    spy->acquire = (vulkan_spy_fault_t){VK_TIMEOUT, UINT32_MAX};
    run_changes(window, 2);
    emp_check(spy->wait_limit == 0U, "the app waits only one time for a hidden window");

    const uint64_t start_time = SDL_GetTicks();
    for (int i = 0; i < CLICKS; i++) { /* Each click changes the UI, thus it also draws a frame. */
        push_click(window);
        run_changes(window, 1);
    }
    const uint64_t time = SDL_GetTicks() - start_time;
    SDL_Log("The app handled %u clicks in %u ms.", button.clicks, (unsigned int)time);
    emp_check(button.clicks == CLICKS, "the app handles the input of a hidden window");
    emp_check(time < (uint64_t)CLICKS * 80U, "a hidden window does not delay the input");

    emp_test_run_window(100);
    const unsigned int submissions = spy->submissions;
    emp_test_run_window(1000);
    emp_check(spy->submissions == submissions, "a hidden window submits no frame if nothing changes");
    emp_check(spy->presents == presents, "a hidden window shows no image");

    spy->acquire.count = 0; /* The window is visible again. The app gets no event and changes nothing. */
    emp_test_run_window(SHOW_AGAIN_TIME);
    emp_check(spy->presents == presents + 1U, "the window shows one image when it is visible again");
    emp_check(emp_test_shows_now(window), "the window shows the last change when it is visible again");
    run_changes(window, 1);
    emp_check(spy->wait_limit > 0U, "the app waits for a visible window again");
}

/* --- Errors --- */

static void check_failed_submission(vulkan_spy_t *spy, test_window_t *window)
{
    emp_test_run_window(SETTLE_TIME);
    const unsigned int errors = emp_test_log_count(EMP_LOG_ERROR);
    /* The delays between the tries are 0, 50, 100, 200 and 400 ms. */
    spy->submit = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_DEVICE_MEMORY, 6};
    run_changes(window, 10);
    emp_test_run_window(1500);
    emp_check(emp_test_shows(window), "the window shows all changes after the errors");
    emp_check(spy->submit.count == 0U, "six submissions fail");
    emp_check(emp_test_log_count(EMP_LOG_ERROR) == errors + 6U, "the log contains each failed submission");
    emp_check(spy->open_swapchains == 1U && spy->open_devices == 1U, "no old Vulkan object is left");
}

static void check_unsupported(vulkan_spy_t *spy)
{
    emp_window_t *window = NULL;
    spy->no_copy = true;
    unsigned int errors = emp_test_log_count(EMP_LOG_ERROR);
    emp_check(emp_window_open(NULL, &window) == EMP_ERROR_NOT_SUPPORTED && window == NULL,
              "a window does not open if the GPU cannot copy to it");
    emp_check(emp_test_log_count(EMP_LOG_ERROR) == errors + 1U, "the log contains the reason");
    spy->no_copy = false;

    spy->only_srgb = true;
    errors = emp_test_log_count(EMP_LOG_ERROR);
    emp_check(emp_window_open(NULL, &window) == EMP_ERROR_NOT_SUPPORTED && window == NULL,
              "a window does not open if it would change the colors");
    emp_check(emp_test_log_count(EMP_LOG_ERROR) == errors + 1U, "the log contains the reason");
    spy->only_srgb = false;
}

static void check_missing_mode(vulkan_spy_t *spy)
{
    const unsigned int warnings = emp_test_log_count(EMP_LOG_WARNING);
    spy->only_fifo = true;
    test_window_t window;
    emp_test_open_window(&window, "Empennage missing mode", EMP_PRESENT_LATEST);
    if (window.window == NULL) {
        return;
    }
    emp_check(emp_test_shows(&window), "the window opens without the present mode");
    emp_check(spy->swapchain.presentMode == VK_PRESENT_MODE_FIFO_KHR, "the window uses the vertical sync");
    emp_check(emp_window_set_size(window.window, 300, 200) == EMP_OK && emp_test_has_size(&window, 300, 200) &&
                  emp_test_shows(&window),
              "the window changes its size");
    emp_check(emp_test_log_count(EMP_LOG_WARNING) == warnings + 1U, "the log contains one warning");
    emp_check(emp_window_close(window.window) == EMP_OK, "the window closes");
    spy->only_fifo = false;
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    vulkan_spy_t *spy = emp_test_start_vulkan_app();
    if (spy == NULL) {
        return emp_check_exit_code();
    }
    test_window_t window;
    emp_test_open_window(&window, "Empennage errors", EMP_PRESENT_VSYNC);
    if (window.window == NULL) {
        return emp_check_exit_code();
    }
    emp_check(emp_test_shows(&window), "the window shows the widgets");
    check_out_of_date(spy, &window);
    check_suboptimal(spy, &window);
    check_blocked(spy, &window);
    check_failed_submission(spy, &window);
    check_unsupported(spy);
    emp_check(emp_window_close(window.window) == EMP_OK, "the window closes");
    check_missing_mode(spy);
    emp_test_stop_vulkan_app();
    return emp_check_exit_code();
}
