/* The event loop of an idle app waits. A timer or a different thread ends the wait. An animation runs at the frequency of
 * the monitor. */

#include "../window_private.h"
#include "real_window.h"

#include <emp_internal/platform.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

enum {
    IDLE_TIME = 1000,       /* milliseconds */
    /* Windows counts in units of 16 ms. A loop that does not wait uses more than 600 ms, and a loop that looks for events
     * each millisecond uses approximately 40 ms. */
    IDLE_CPU_TIME_MAX = 25,
    STEP_TIME_MAX = 10000,
    WAKE_DELAY = 100,
    ANIMATION_TIME = 1000
};

/* Returns the CPU time of all threads of this program in milliseconds. */
static uint64_t used_cpu_time(void)
{
#if defined(_WIN32)
    /* clock() of Windows is not the CPU time. */
    FILETIME created;
    FILETIME ended;
    FILETIME kernel;
    FILETIME user;
    emp_check(GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user) != 0, "the CPU time is known");
    const uint64_t kernel_time = (uint64_t)kernel.dwHighDateTime << 32U | kernel.dwLowDateTime;
    const uint64_t user_time = (uint64_t)user.dwHighDateTime << 32U | user.dwLowDateTime;
    return (kernel_time + user_time) / 10000U; /* The unit is 100 ns. */
#else
    const clock_t time = clock();
    emp_check(time != (clock_t)-1, "the CPU time is known");
    return (uint64_t)time * 1000U / (uint64_t)CLOCKS_PER_SEC;
#endif
}

static void count_frame(lv_event_t *event)
{
    unsigned int *frames = lv_event_get_user_data(event);
    (*frames)++;
}

static void move_box(void *box, int32_t x)
{
    lv_obj_set_x(box, x);
}

/* A box moves now, and each frame has a new position. */
static void check_frame_rate(emp_window_t *window)
{
    unsigned int frames = 0;
    lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    emp_check(lv_display_add_event_cb(display, count_frame, LV_EVENT_RENDER_READY, &frames) != NULL,
              "the display accepts a callback");
    const uint64_t start_time = SDL_GetTicks();
    emp_test_run_window(ANIMATION_TIME);
    const float time = (float)(SDL_GetTicks() - start_time) / 1000.0f;
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
    const float frequency = mode != NULL && mode->refresh_rate > 0.0f ? mode->refresh_rate : 60.0f;
    SDL_Log("The window drew %u frames in %.2f s. The monitor has %.2f Hz.", frames, (double)time, (double)frequency);
    /* A busy CI computer loses frames. With the default period of LVGL there are 30 frames in one second. */
    emp_check((float)frames > 40.0f * time, "an animation is smooth");
    emp_check((float)frames < 1.2f * frequency * time, "the window draws no frames that the monitor does not show");
    (void)lv_display_remove_event_cb_with_user_data(display, count_frame, &frames);
}

static void check_animation(emp_window_t *window)
{
    lv_obj_t *box = lv_obj_create(emp_window_screen(window));
    emp_test_run_window(300); /* The window opens and draws its first frame. */
    lv_anim_t animation;
    lv_anim_init(&animation);
    lv_anim_set_var(&animation, box);
    lv_anim_set_exec_cb(&animation, move_box);
    lv_anim_set_values(&animation, 0, 1000);
    lv_anim_set_duration(&animation, 2 * ANIMATION_TIME);
    emp_check(lv_anim_start(&animation) != NULL, "an animation starts");
    check_frame_rate(window);
    lv_obj_delete(box);
}

/* The transitions of the style module have their own timer. */
static void check_transition(emp_window_t *window)
{
    static const emp_style_t style = {.left = EMP_ZERO, .transition = EMP_TRANSITION_ALL, .duration = 2 * ANIMATION_TIME,
                                      .ease = EMP_EASE_LINEAR, .hover = {.left = 250}};
    emp_check(emp_motion_set(EMP_MOTION_FULL) == EMP_OK, "the test does not use the setting of this computer");
    lv_obj_t *box = lv_obj_create(emp_window_screen(window));
    emp_check(emp_style_apply(box, &style) == EMP_OK, "the box accepts the style");
    emp_test_run_window(100);
    lv_obj_add_state(box, LV_STATE_HOVERED);
    check_frame_rate(window);
    emp_test_run_window(ANIMATION_TIME + 200); /* check_idle comes next. The transition is complete. */
}

static void check_idle(emp_window_t *window)
{
    unsigned int frames = 0;
    lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    emp_check(lv_display_add_event_cb(display, count_frame, LV_EVENT_RENDER_READY, &frames) != NULL,
              "the display accepts a callback");
    emp_check(lv_obj_invalidate(emp_window_screen(window)) == LV_RESULT_OK, "the window must draw again");
    emp_test_run_window(300);
    emp_check(frames > 0U, "the window draws a change");

    frames = 0;
    const uint64_t start_time = SDL_GetTicks();
    const uint64_t start_cpu_time = used_cpu_time();
    emp_test_run_window(IDLE_TIME);
    const uint64_t cpu_time = used_cpu_time() - start_cpu_time;
    const uint64_t time = SDL_GetTicks() - start_time;
    SDL_Log("The idle app used %u ms of CPU time in %u ms.", (unsigned int)cpu_time, (unsigned int)time);
    emp_check(cpu_time <= IDLE_CPU_TIME_MAX, "an idle app uses almost no CPU time");
    emp_check(frames == 0U, "an idle app draws no frame");
    emp_check(time >= IDLE_TIME && time < 2 * IDLE_TIME, "an LVGL timer ends the wait at the correct time");
    (void)lv_display_remove_event_cb_with_user_data(display, count_frame, &frames);
}

static int SDLCALL wake_later(void *user_data)
{
    (void)user_data;
    SDL_Delay(WAKE_DELAY);
    emp_platform_window_system()->wake();
    return 0;
}

static void check_wake(void)
{
    const uint64_t start_time = SDL_GetTicks();
    SDL_Thread *thread = SDL_CreateThread(wake_later, "wake", NULL);
    emp_check(thread != NULL, "a thread starts");
    emp_check(emp_platform_step(STEP_TIME_MAX) == EMP_OK, "the event loop does one step");
    const uint64_t time = SDL_GetTicks() - start_time;
    emp_check(time >= WAKE_DELAY / 2 && time < STEP_TIME_MAX / 2, "a different thread wakes the event loop");
    SDL_WaitThread(thread, NULL);

    emp_platform_window_system()->wake();
    const uint64_t second_time = SDL_GetTicks();
    emp_check(emp_platform_step(STEP_TIME_MAX) == EMP_OK && SDL_GetTicks() - second_time < STEP_TIME_MAX / 2,
              "a wake before the wait is not lost");
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    emp_window_t *window = NULL;
    emp_test_start_window_app();
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "Empennage idle test", .width = 320, .height = 240},
                              &window) == EMP_OK,
              "a window opens");
    check_animation(window);
    check_transition(window);
    check_idle(window);
    check_wake();
    emp_check(emp_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
