/* An app with a theme watch stays idle: it uses almost no CPU time and draws no frame. */

#include "../../platform/tests/cpu_time.h"
#include "../../platform/tests/real_window.h"

#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL_log.h>

enum {
    IDLE_TIME = 1000,      /* milliseconds */
    IDLE_CPU_TIME_MAX = 25 /* the limit of platform_event_loop, which has no watch */
};

static void count_frame(lv_event_t *event)
{
    unsigned int *frames = lv_event_get_user_data(event);
    (*frames)++;
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    emp_window_t *window = NULL;
    emp_test_start_window_app();
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "Empennage theme watch", .width = 320, .height = 240},
                              &window) == EMP_OK,
              "a window opens");
    emp_check(emp_theme_watch(EMP_EXAMPLE_THEME) == EMP_OK, "the watch starts");
    unsigned int frames = 0;
    lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    emp_check(lv_display_add_event_cb(display, count_frame, LV_EVENT_RENDER_READY, &frames) != NULL,
              "the display accepts a callback");
    emp_test_run_window(500); /* The window opens and draws its first frame. */

    frames = 0;
    const uint64_t start = emp_test_cpu_time();
    emp_test_run_window(IDLE_TIME);
    const uint64_t cpu_time = emp_test_cpu_time() - start;
    SDL_Log("The app used %u ms of CPU time in %d ms.", (unsigned int)cpu_time, (int)IDLE_TIME);
    emp_check(cpu_time <= IDLE_CPU_TIME_MAX, "an idle app with a watch uses almost no CPU time");
    emp_check(frames == 0U, "a watch draws no frame");
    emp_check(emp_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
