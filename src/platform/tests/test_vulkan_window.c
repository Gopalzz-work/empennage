/* A window of the system shows the image of the Vulkan renderer. The test reads the image from the window system. */

#include "real_window.h"
#include "system_user.h"
#include "vulkan_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

enum { SETTLE_TIME = 300 /* milliseconds. The window draws all changes in this time. */ };

/* Each image of a swapchain has the content of an older frame. The test looks after different numbers of frames, thus it
 * sees each image of the swapchain. It looks only one time, because a second frame could hide an error. */
static void check_changes(const vulkan_spy_t *spy, test_window_t *window)
{
    enum { FIRST_FRAMES = 8, FRAMES = 20 };
    static const uint32_t colors[] = {0xA855F7, 0x3B82F6, 0xF97316, 0x14B8A6};
    bool correct = true;
    int change = 0;
    for (int frames = 1; frames <= FIRST_FRAMES; frames++) {
        for (int i = 0; i < frames; i++) {
            emp_test_set_color(window, change % TEST_BOX_COUNT, colors[change % 4]);
            emp_test_run_window(40);
            change++;
        }
        emp_test_run_window(100);
        correct = emp_test_shows_now(window) && correct;
    }
    emp_check(correct, "the window shows all changes in each frame");

    emp_test_run_window(SETTLE_TIME);
    uint64_t copied_pixels = 0;
    uint64_t allocations = 0;
    unsigned int presents = 0;
    for (int i = 0; i < FRAMES; i++) {
        if (i == FIRST_FRAMES) { /* Each image of the swapchain got all pixels after the last look. */
            copied_pixels = spy->copied_pixels;
            presents = spy->presents;
            allocations = emp_test_own_allocation_count();
        }
        emp_test_set_color(window, i % TEST_BOX_COUNT, colors[i % 4]);
        emp_test_run_window(40);
    }
    const uint64_t frame_pixels = (spy->copied_pixels - copied_pixels) / (FRAMES - FIRST_FRAMES);
    SDL_Log("A frame with a change of 1600 pixels copies %u pixels to the window.", (unsigned int)frame_pixels);
    emp_check(emp_test_own_allocation_count() == allocations, "Empennage allocates no memory in a steady frame");
    emp_check(spy->presents - presents == FRAMES - FIRST_FRAMES, "the window shows each frame one time");
    emp_check(frame_pixels >= 1600U && frame_pixels <= (uint64_t)TEST_BOX_COUNT * 1600U,
              "the window gets only the areas that changed since it showed the image");
    emp_check(emp_test_shows(window), "the window shows the last change");
}

static void check_idle(const vulkan_spy_t *spy)
{
    emp_test_run_window(SETTLE_TIME);
    const unsigned int submissions = spy->submissions;
    const unsigned int presents = spy->presents;
    emp_test_run_window(1000);
    emp_check(spy->submissions == submissions, "an idle window submits no frame to the GPU");
    emp_check(spy->presents == presents, "an idle window shows no new image");
}

static void check_minimized(const vulkan_spy_t *spy, test_window_t *window)
{
    system_user_minimize(window->system_window);
    emp_test_run_window(SETTLE_TIME);
    emp_check((SDL_GetWindowFlags(window->system_window) & SDL_WINDOW_MINIMIZED) != 0U, "the window is minimized");
    const unsigned int presents = spy->presents;
    emp_test_set_color(window, 0, 0xEC4899);
    const uint64_t start_time = SDL_GetTicks();
    emp_test_run_window(100);
    emp_check(SDL_GetTicks() - start_time < 1000U, "a minimized window does not stop the app");
    emp_check(spy->presents == presents, "a minimized window shows no image");
    const unsigned int submissions = spy->submissions;
    emp_test_run_window(SETTLE_TIME);
    emp_check(spy->submissions == submissions, "a minimized window submits no frame if nothing changes");

    system_user_restore(window->system_window);
    emp_test_run_window(SETTLE_TIME);
    emp_check((SDL_GetWindowFlags(window->system_window) & SDL_WINDOW_MINIMIZED) == 0U, "the window is not minimized");
    emp_check(emp_test_shows(window), "the window shows the change after the user restores it");
}

/* On Windows, the surface can have no size before the app gets the event for it. */
static void check_no_size(vulkan_spy_t *spy, const test_window_t *window)
{
    const unsigned int swapchains = spy->swapchains;
    spy->no_size = true;
    emp_check(emp_window_set_size(window->window, 300, 200) == EMP_OK && emp_test_has_size(window, 300, 200),
              "the app changes the size");
    emp_test_run_window(SETTLE_TIME);
    emp_check(spy->swapchains == swapchains, "a surface without a size gets no swapchain");
    spy->no_size = false;
    emp_check(emp_window_set_size(window->window, 320, 240) == EMP_OK && emp_test_has_size(window, 320, 240),
              "the app changes the size again");
    emp_check(emp_test_shows(window), "the window shows the image after the surface has a size again");
}

/* --- Present modes --- */

static VkPresentModeKHR expected_mode(const vulkan_spy_t *spy, emp_present_mode_t mode)
{
    static const VkPresentModeKHR modes[] = {
        [EMP_PRESENT_VSYNC] = VK_PRESENT_MODE_FIFO_KHR,
        [EMP_PRESENT_LATEST] = VK_PRESENT_MODE_MAILBOX_KHR,
        [EMP_PRESENT_IMMEDIATE] = VK_PRESENT_MODE_IMMEDIATE_KHR,
    };
    const bool available = (spy->present_modes & 1U << (uint32_t)modes[mode]) != 0U;
    return available ? modes[mode] : VK_PRESENT_MODE_FIFO_KHR;
}

static void check_mode(vulkan_spy_t *spy, emp_present_mode_t mode)
{
    static const int sizes[][2] = {{400, 300}, {201, 180}, {480, 351}, {320, 240}};
    test_window_t window;
    emp_test_open_window(&window, "Empennage present mode", mode);
    if (window.window == NULL) {
        return;
    }
    emp_check(emp_test_shows(&window), "the window shows the widgets");
    emp_check(spy->swapchain.presentMode == expected_mode(spy, mode), "the window has the present mode of the app");
    SDL_Log("Mode %d of Empennage is mode %d of Vulkan.", (int)mode, (int)spy->swapchain.presentMode);
    bool correct = true;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        emp_check(emp_window_set_size(window.window, sizes[i][0], sizes[i][1]) == EMP_OK, "the app changes the size");
        correct = emp_test_has_size(&window, sizes[i][0], sizes[i][1]) && emp_test_shows(&window) && correct;
    }
    emp_check(correct, "the window shows the full UI after each change of the size");
    for (int i = 0; i < 20; i++) { /* The next size can come before the window shows the last one. */
        emp_check(emp_window_set_size(window.window, 300 + i * 7, 280 - i * 3) == EMP_OK, "the app changes the size");
        emp_test_run_window(5);
    }
    emp_check(emp_test_has_size(&window, 433, 223) && emp_test_shows(&window), "the window shows the last size");
    emp_check(spy->open_swapchains == 1U, "the window has one swapchain");
    emp_check(emp_window_close(window.window) == EMP_OK, "the window closes");
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    for (int i = 0; i < 2; i++) { /* The second round shows that the first one left nothing behind. */
        vulkan_spy_t *spy = emp_test_start_vulkan_app();
        if (spy == NULL) {
            return emp_check_exit_code();
        }
        test_window_t window;
        emp_test_open_window(&window, "Empennage Vulkan test", EMP_PRESENT_VSYNC);
        if (window.window == NULL) {
            return emp_check_exit_code();
        }
        emp_check(emp_test_shows(&window), "the window shows the widgets");
        check_changes(spy, &window);
        check_idle(spy);
        check_minimized(spy, &window);
        check_no_size(spy, &window);
        emp_check(emp_window_close(window.window) == EMP_OK, "the window closes");
        check_mode(spy, i == 0 ? EMP_PRESENT_LATEST : EMP_PRESENT_IMMEDIATE);
        if (i == 0) {
            check_mode(spy, EMP_PRESENT_VSYNC);
        }
        emp_test_stop_vulkan_app();
    }
    return emp_check_exit_code();
}
