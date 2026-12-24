#include "cases.h"
#include "computer.h"

#include <emp_internal/platform.h>

#include <SDL3/SDL_timer.h>
#include <stdio.h>
#include <string.h>

enum {
    FRAME_PERIOD = 16,     /* milliseconds of the clock of LVGL */
    WARM_UP_FRAMES = 30,   /* or fewer in a short run. The transitions then run, and the caches are full. */
    SCROLL_STEP = 8,       /* logical pixels are display pixels at a scale of 1 */
    CHANGED_BUTTONS = 32   /* that get the hover state in one frame. The same number loses it. */
};

const char *const frame_part_keys[PART_COUNT] = {
    [PART_FRAME] = "frame",   [PART_CPU] = "cpu",     [PART_CHANGE] = "change",
    [PART_TIMERS] = "timers", [PART_LAYOUT] = "layout", [PART_DRAW] = "draw",
    [PART_DRIVER] = "driver", [PART_THREADS] = "threads", [PART_GPU] = "gpu",
};

/* --- Clock --- */

static uint32_t clock_time;

static uint32_t read_clock(void)
{
    return clock_time;
}

void benchmark_take_control(lv_display_t *display)
{
    lv_tick_set_cb(read_clock);
    lv_timer_set_period(lv_display_get_refr_timer(display), INT32_MAX);
}

/* --- The changes of each case --- */

static emp_result_t change_nothing(benchmark_app_t *app, uint32_t frame)
{
    (void)app;
    (void)frame;
    return EMP_OK;
}

static emp_result_t draw_again(benchmark_app_t *app, uint32_t frame)
{
    (void)frame;
    (void)lv_obj_invalidate(app->scene.page); /* The page is always visible. */
    return EMP_OK;
}

/* Down to the end and up again */
static emp_result_t scroll(benchmark_app_t *app, uint32_t frame)
{
    const int32_t end = lv_obj_get_scroll_y(app->scene.page) + lv_obj_get_scroll_bottom(app->scene.page);
    const int32_t steps = LV_MAX(end / SCROLL_STEP, 1);
    const int32_t step = (int32_t)(frame % (uint32_t)(2 * steps));
    lv_obj_scroll_to_y(app->scene.page, (step < steps ? step : 2 * steps - step) * SCROLL_STEP, LV_ANIM_OFF);
    return EMP_OK;
}

static emp_result_t change_theme(benchmark_app_t *app, uint32_t frame)
{
    return app->ui->set_dark(frame % 2U == 0U);
}

static void set_hover(benchmark_app_t *app, uint32_t group, bool on)
{
    for (uint32_t i = 0; i < CHANGED_BUTTONS; i++) {
        const uint32_t index = (group * CHANGED_BUTTONS + i) % SCENE_VISIBLE_BUTTONS;
        lv_obj_set_state(app->scene.buttons[index], LV_STATE_HOVERED, on);
    }
}

/* The hover state moves through all visible buttons. The transitions of the earlier frames also run. */
static emp_result_t change_states(benchmark_app_t *app, uint32_t frame)
{
    enum { GROUPS = SCENE_VISIBLE_BUTTONS / CHANGED_BUTTONS };
    set_hover(app, (frame + GROUPS - 1U) % GROUPS, false);
    set_hover(app, frame % GROUPS, true);
    return EMP_OK;
}

const benchmark_case_t benchmark_cases[CASE_COUNT] = {
    {"idle", "Steady UI, no change and no new frame", false, 1, change_nothing},
    {"steady", "Steady UI, each frame draws all widgets again", true, 1, draw_again},
    {"scroll", "Scroll by 8 pixels in each frame", true, 1, scroll},
    {"theme", "New theme in each frame. It has one tenth of the frames", true, 10, change_theme},
    {"states", "64 state changes in each frame, with transitions", true, 1, change_states},
};

/* --- Frames --- */

static double milliseconds(uint64_t nanoseconds)
{
    return (double)nanoseconds / 1e6;
}

static void set_timer_frame(benchmark_app_t *app, uint32_t frame)
{
    if (app->timer != NULL) {
        app->timer->frame = frame;
        app->timer->call_time = 0;
    }
}

/* index is the place of the GPU time. frame selects the change. */
static emp_result_t run_frame(benchmark_app_t *app, const benchmark_case_t *used_case, uint32_t frame, uint32_t index,
                              double values[PART_COUNT])
{
    set_timer_frame(app, index);
    const uint64_t start = SDL_GetTicksNS();
    const uint64_t threads = computer_process_time();
    const uint64_t begin = computer_thread_time();
    emp_result_t result = used_case->change(app, frame);
    const uint64_t changed = computer_thread_time();
    clock_time += FRAME_PERIOD;
    if (result == EMP_OK) {
        result = emp_platform_step(0);
    }
    const uint64_t stepped = computer_thread_time();
    if (used_case->draws) {
        lv_obj_update_layout(app->scene.page);
    }
    const uint64_t placed = computer_thread_time();
    if (used_case->draws) {
        lv_refr_now(app->display);
    }
    const uint64_t end = computer_thread_time();
    const uint64_t calls = app->timer != NULL ? app->timer->call_time : 0U;
    values[PART_FRAME] = milliseconds(SDL_GetTicksNS() - start);
    values[PART_CPU] = milliseconds(end - begin);
    values[PART_CHANGE] = milliseconds(changed - begin);
    values[PART_TIMERS] = milliseconds(stepped - changed);
    values[PART_LAYOUT] = milliseconds(placed - stepped);
    values[PART_DRAW] = milliseconds(end - placed) - milliseconds(calls);
    values[PART_DRIVER] = milliseconds(calls);
    values[PART_THREADS] = milliseconds(computer_process_time() - threads);
    values[PART_GPU] = 0.0; /* It is not complete yet. */
    return result;
}

emp_result_t benchmark_draw(benchmark_app_t *app)
{
    double values[PART_COUNT];
    return run_frame(app, &benchmark_cases[1], 0, FRAMES_MAX, values);
}

static bool has_part(const benchmark_app_t *app, const benchmark_case_t *used_case, frame_part_t part)
{
    if (!used_case->draws) {
        return part == PART_CPU;
    }
    return part == PART_DRIVER ? app->timer != NULL
                               : part != PART_GPU || (app->timer != NULL && app->timer->has_gpu_time);
}

static void add_samples(const benchmark_app_t *app, const benchmark_case_t *used_case, uint32_t frames,
                        double values[][PART_COUNT])
{
    for (int part = 0; part < PART_COUNT; part++) {
        char key[32];
        (void)snprintf(key, sizeof(key), "%s.%s", used_case->key, frame_part_keys[part]);
        for (uint32_t i = 0; i < frames && has_part(app, used_case, (frame_part_t)part); i++) {
            app->add_sample(key, part == PART_GPU ? milliseconds(app->timer->gpu_time[i]) : values[i][part],
                            app->user_data);
        }
    }
}

emp_result_t benchmark_run_case(benchmark_app_t *app, const benchmark_case_t *used_case, uint32_t all_frames)
{
    static double values[FRAMES_MAX][PART_COUNT];
    emp_result_t result = all_frames >= 1U && all_frames <= FRAMES_MAX ? EMP_OK : EMP_ERROR_INVALID_ARGUMENT;
    const uint32_t frames = LV_MAX(all_frames / used_case->divisor, 1U);
    const uint32_t warm_up_frames = LV_MIN(WARM_UP_FRAMES / used_case->divisor, frames);
    for (uint32_t i = 0; i < warm_up_frames && result == EMP_OK; i++) {
        result = run_frame(app, used_case, i, FRAMES_MAX, values[0]);
    }
    if (app->timer != NULL) {
        app->timer->collect();
        app->timer->presents = 0;
        (void)memset(app->timer->gpu_time, 0, sizeof(app->timer->gpu_time));
    }
    for (uint32_t i = 0; i < frames && result == EMP_OK; i++) {
        result = run_frame(app, used_case, warm_up_frames + i, i, values[i]);
    }
    if (result != EMP_OK) {
        return result;
    }
    if (app->timer != NULL) {
        app->timer->collect();
        if (app->has_window && used_case->draws && app->timer->presents != frames) {
            return EMP_ERROR_SYSTEM;
        }
    }
    add_samples(app, used_case, frames, values);
    return EMP_OK;
}

/* --- New buttons --- */

emp_result_t benchmark_run_buttons(benchmark_app_t *app, uint32_t rounds)
{
    lv_obj_t *screen = lv_display_get_screen_active(app->display);
    for (uint32_t round = 0; round < rounds; round++) {
        lv_obj_t *parent = lv_obj_create(screen);
        if (parent == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
        lv_obj_set_size(parent, LV_PCT(100), LV_PCT(100));
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_ROW_WRAP);
        const uint64_t begin = computer_thread_time();
        bool complete = true;
        for (int i = 0; i < NEW_BUTTONS && complete; i++) {
            complete = app->ui->create_button(parent, "Button") != NULL;
        }
        const uint64_t created = computer_thread_time();
        lv_obj_update_layout(parent);
        const uint64_t end = computer_thread_time();
        lv_obj_delete(parent);
        if (!complete) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
        app->add_sample("buttons.create", milliseconds(created - begin), app->user_data);
        app->add_sample("buttons.layout", milliseconds(end - created), app->user_data);
    }
    return EMP_OK;
}
