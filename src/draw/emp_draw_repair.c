/* Repairs the renderer after an error, and limits the number of tries.
 *
 * If a frame failed, the renderer makes all of its objects again, and all displays draw a full frame. If a frame is only
 * incomplete, the displays draw again. LVGL does not permit a change of its displays while it draws, thus a timer does the
 * repair. The app handles its input and its messages between two tries.
 *
 * docs/renderers.md describes the rule for the user. */

#include "draw_private.h"

#include <emp_internal/log.h>

enum {
    TRIES_MAX = 10, /* The tries need approximately 26 s. A new GPU driver usually starts in this time. */
    /* milliseconds */
    FIRST_DELAY = 50,    /* before the second try. Each later delay is twice the last one. */
    PAUSE_TIME = 10000,  /* after the error of emp_run */
    STABLE_TIME = 10000, /* An error after this time starts a new series of tries. */
    CHECK_TIME = 2000    /* between two checks of an idle app */
};

static lv_timer_t *repair_timer; /* It runs only while a repair waits. */
static lv_timer_t *check_timer;  /* It runs only while the user can see a window. */
static bool needs_restart;       /* The next repair makes all objects again. */
static unsigned int tries;       /* in this series */
static uint32_t last_try;        /* the time of LVGL */
static emp_result_t final_error; /* the error of a series without success, for emp_run */

/* Writes the time until the next try. Returns false if this error ends the series. */
static bool count_try(uint32_t *delay)
{
    if (lv_tick_elaps(last_try) >= STABLE_TIME) {
        tries = 0;
    }
    if (tries == TRIES_MAX) {
        tries = 0;
        *delay = PAUSE_TIME;
        return false;
    }
    *delay = tries > 0U ? (uint32_t)FIRST_DELAY << (tries - 1U) : 0U;
    tries++;
    return true;
}

static void repair_after(uint32_t delay)
{
    lv_timer_set_period(repair_timer, delay);
    lv_timer_reset(repair_timer);
    lv_timer_resume(repair_timer);
}

void emp_draw_repair_later(emp_result_t error)
{
    const bool is_new = error != EMP_OK && !needs_restart;
    if (!is_new && !lv_timer_get_paused(repair_timer)) {
        return; /* A repair waits already. */
    }
    if (is_new) {
        emp_log(EMP_LOG_WARNING, "The Vulkan renderer failed: %s. It makes all of its objects again.",
                emp_result_text(error));
        needs_restart = true;
    }
    uint32_t delay = 0;
    if (count_try(&delay)) {
        repair_after(delay);
    } else if (needs_restart) {
        emp_log(EMP_LOG_ERROR, "The Vulkan renderer failed %d times: %s. emp_run returns the error.", (int)TRIES_MAX,
                emp_result_text(error));
        final_error = error;
        repair_after(delay);
    } else {
        emp_log(EMP_LOG_ERROR, "The Vulkan renderer cannot draw some items of the UI.");
    }
}

static void repair(lv_timer_t *timer)
{
    lv_timer_pause(timer);
    last_try = lv_tick_get();
    if (needs_restart) {
        const emp_result_t result = emp_draw_restart(tries > 1U);
        if (result != EMP_OK) {
            emp_draw_repair_later(result);
            return;
        }
        needs_restart = false;
        emp_log(EMP_LOG_INFO, "The Vulkan renderer works again.");
    }
    emp_draw_all_displays();
}

bool emp_draw_waits_for_restart(void)
{
    return needs_restart;
}

emp_result_t emp_draw_take_final_error(void)
{
    const emp_result_t error = final_error;
    final_error = EMP_OK;
    return error;
}

/* --- Check of an idle app --- */

/* An idle app draws no frame, thus it does not see the reset of the driver. Its windows would stay black. */
static void check_device(lv_timer_t *timer)
{
    if (needs_restart || !emp_draw_has_visible_window()) {
        lv_timer_pause(timer); /* The next frame starts it again. */
        return;
    }
    const emp_result_t result = emp_gpu_check_device();
    if (result != EMP_OK) {
        emp_draw_repair_later(result);
    }
}

void emp_draw_check_later(void)
{
    if (emp_draw_has_visible_window()) {
        lv_timer_reset(check_timer);
        lv_timer_resume(check_timer);
    }
}

/* --- Start and stop --- */

emp_result_t emp_draw_repair_start(void)
{
    needs_restart = false;
    tries = 0;
    final_error = EMP_OK;
    repair_timer = lv_timer_create(repair, 0, NULL);
    check_timer = lv_timer_create(check_device, CHECK_TIME, NULL);
    if (repair_timer == NULL || check_timer == NULL) {
        emp_draw_repair_stop();
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_timer_pause(repair_timer);
    lv_timer_pause(check_timer);
    return EMP_OK;
}

void emp_draw_repair_stop(void)
{
    if (repair_timer != NULL) {
        lv_timer_delete(repair_timer);
    }
    if (check_timer != NULL) {
        lv_timer_delete(check_timer);
    }
    repair_timer = NULL;
    check_timer = NULL;
}
