/* A slow, hidden or minimized window does not stop the other windows. The test counts the frames of a fast window beside it. */

#include "real_window.h"
#include "system_user.h"
#include "vulkan_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

enum {
    MEASURE_TIME = 1500, /* milliseconds */
    SLOW_PERIOD = 80,    /* milliseconds. The app would wait for such a window if it was the only one. */
    HIDDEN_PERIOD = 60 * 1000
};

/* --- Animation --- */

/* Changes the window before each frame, thus the app draws as many frames as it can. */
static void paint(lv_timer_t *timer)
{
    static unsigned int step;
    test_window_t *window = lv_timer_get_user_data(timer);
    emp_test_set_color(window, (int)(step % TEST_BOX_COUNT), step * 0x010305U & 0xFFFFFFU);
    step++;
}

typedef struct rates {
    float fast; /* frames in one second */
    float slow;
} rates_t;

/* Animates both windows. slow can be NULL. */
static rates_t measure(vulkan_spy_t *spy, test_window_t *fast, test_window_t *slow, const char *name)
{
    lv_timer_t *fast_timer = lv_timer_create(paint, 1, fast);
    lv_timer_t *slow_timer = slow != NULL ? lv_timer_create(paint, 1, slow) : NULL;
    emp_test_run_window(200); /* The first frames fill the swapchains. */
    const unsigned int presents = spy->presents;
    const unsigned int slow_presents = spy->watch.presents;
    const uint64_t start_time = SDL_GetTicks();
    emp_test_run_window(MEASURE_TIME);
    const float seconds = (float)(SDL_GetTicks() - start_time) / 1000.0F;
    const unsigned int slow_frames = spy->watch.presents - slow_presents;
    const rates_t rates = {
        .fast = (float)(spy->presents - presents - slow_frames) / seconds,
        .slow = (float)slow_frames / seconds,
    };
    lv_timer_delete(fast_timer);
    if (slow_timer != NULL) {
        lv_timer_delete(slow_timer);
    }
    SDL_Log("%s: %.1f frames in one second, and %.1f in the slow window", name, (double)rates.fast, (double)rates.slow);
    return rates;
}

/* Animates both windows. The load of the computer changes the frame rates. Thus a low frame rate counts only if the fast
 * window alone was faster directly before, in each of several tries. alone gets its newest frame rate. */
static rates_t measure_beside(vulkan_spy_t *spy, test_window_t *fast, test_window_t *slow, const char *name,
                              float *alone, rates_t minimum)
{
    enum { TRIES = 4 };
    rates_t rates = measure(spy, fast, slow, name);
    for (int i = 1; i < TRIES && (rates.fast < *alone * minimum.fast || rates.slow < minimum.slow); i++) {
        *alone = measure(spy, fast, NULL, "The fast window alone, one more time").fast;
        rates = measure(spy, fast, slow, name);
    }
    return rates;
}

/* --- Checks --- */

/* The part of the frame rate that the fast window keeps beside a different window. Other programs use the computer too. */
#define ENOUGH 0.8F

/* As a user who moves the edge of the window all the time */
static void change_size(lv_timer_t *timer)
{
    static int step;
    const test_window_t *window = lv_timer_get_user_data(timer);
    emp_check(emp_window_set_size(window->window, 320 + step % 40, 240 + step % 30) == EMP_OK, "the size changes");
    step++;
}

/* is_late: the driver returns an image before it is free. */
static void check_slow(vulkan_spy_t *spy, test_window_t *fast, test_window_t *slow, float *alone, bool is_late)
{
    const float slow_rate = 1000.0F / (float)SLOW_PERIOD * 0.6F;
    spy->watch.is_late = is_late;
    spy->watch.period = SLOW_PERIOD;
    rates_t rates = measure_beside(spy, fast, slow,
                                   is_late ? "Beside a slow window with late images" : "Beside a slow window", alone,
                                   (rates_t){.fast = ENOUGH, .slow = slow_rate});
    emp_check(rates.fast >= *alone * ENOUGH, "a slow window does not stop the other window");
    emp_check(rates.slow >= slow_rate, "the slow window also shows new images");
    emp_check(emp_test_shows(slow), "the slow window shows its last change");

    spy->watch.period = HIDDEN_PERIOD;
    rates = measure_beside(spy, fast, slow,
                           is_late ? "Beside a hidden window with late images" : "Beside a hidden window", alone,
                           (rates_t){.fast = ENOUGH});
    emp_check(rates.fast >= *alone * ENOUGH, "a window that gets no image does not stop the other window");
    emp_check(rates.slow == 0.0F, "the system gives no image to the hidden window");
    spy->watch.period = 0;
    emp_check(emp_test_shows(slow), "the hidden window shows its last change when it is visible again");
}

/* A new swapchain needs much time in the driver, thus the other window can lose frames. It must not stop. */
static void check_changing_size(vulkan_spy_t *spy, test_window_t *fast, test_window_t *slow, float *alone)
{
    const rates_t minimum = {.fast = 0.25F};
    lv_timer_t *timer = lv_timer_create(change_size, 30, slow);
    const unsigned int swapchains = spy->swapchains;
    const rates_t rates = measure_beside(spy, fast, slow, "Beside a window that changes its size", alone, minimum);
    lv_timer_delete(timer);
    SDL_Log("The window got %u new swapchains.", spy->swapchains - swapchains);
    emp_check(rates.fast >= *alone * minimum.fast, "a window that changes its size does not stop the other window");
    emp_check(emp_test_shows(slow), "the window shows its last change after the changes of the size");
}

static void check_rates(vulkan_spy_t *spy, test_window_t *fast, test_window_t *slow)
{
    float alone = measure(spy, fast, NULL, "The fast window alone").fast;
    emp_check(alone > 20.0F, "the fast window shows an animation");
    rates_t rates = measure_beside(spy, fast, slow, "Two windows with the same speed", &alone,
                                   (rates_t){.fast = ENOUGH});
    emp_check(rates.fast >= alone * ENOUGH && rates.slow >= rates.fast * ENOUGH,
              "two windows have the frame rate of one window");
    check_slow(spy, fast, slow, &alone, false);
    check_slow(spy, fast, slow, &alone, true);
    check_changing_size(spy, fast, slow, &alone);

    system_user_minimize(slow->system_window);
    rates = measure_beside(spy, fast, slow, "Beside a minimized window", &alone, (rates_t){.fast = ENOUGH});
    emp_check(rates.fast >= alone * ENOUGH, "a minimized window does not stop the other window");
    system_user_restore(slow->system_window);
    emp_check(emp_test_shows(slow) && emp_test_shows(fast), "both windows show their last change");
}

/* The driver never says that the image is free. The app does not wait for it without an end. */
static void check_one_hidden(vulkan_spy_t *spy, test_window_t *window)
{
    spy->watch.is_late = true;
    spy->watch.period = HIDDEN_PERIOD;
    const uint64_t start_time = SDL_GetTicks();
    for (int i = 0; i < 20; i++) {
        emp_test_set_color(window, 0, 0x0B0D0FU * (uint32_t)(i + 1));
        emp_test_run_window(20);
    }
    emp_check(emp_window_close(window->window) == EMP_OK, "the hidden window closes");
    emp_check(SDL_GetTicks() - start_time < 2000U, "the app does not wait for a window that gets no image");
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
    test_window_t fast;
    test_window_t slow;
    emp_test_open_window(&fast, "Empennage fast", EMP_PRESENT_VSYNC);
    emp_check(fast.window != NULL && emp_test_shows(&fast), "the first window shows the widgets");
    emp_test_open_window(&slow, "Empennage slow", EMP_PRESENT_VSYNC);
    if (fast.window == NULL || slow.window == NULL) {
        return emp_check_exit_code();
    }
    emp_check(SDL_SetWindowPosition(fast.system_window, 100, 100) && SDL_SetWindowPosition(slow.system_window, 600, 100),
              "the windows are side by side");
    emp_check(emp_test_shows(&fast) && emp_test_shows(&slow), "the windows show the widgets");
    spy->watch.swapchain = spy->newest_swapchain; /* It belongs to the second window. */
    check_rates(spy, &fast, &slow);
    emp_check(emp_window_close(fast.window) == EMP_OK, "the fast window closes");
    check_one_hidden(spy, &slow);
    emp_test_stop_vulkan_app();
    return emp_check_exit_code();
}
