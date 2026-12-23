/* The cases of the benchmark: one app, one version of the scene, and the time of each frame. */

#ifndef BENCHMARK_CASES_H
#define BENCHMARK_CASES_H

#include "scene.h"
#include "vulkan_timer.h"

#include <empennage/window.h>

/* Receives one value. key is for example "scroll.cpu". Times are in milliseconds. */
typedef void (*sample_fn_t)(const char *key, double value, void *user_data);

typedef struct benchmark_app {
    const scene_ui_t *ui;
    lv_display_t *display;
    scene_t scene;
    vulkan_timer_t *timer; /* NULL: the library is missing, or the renderer is not Vulkan. */
    bool has_window;       /* Each frame must be visible in a window. */
    sample_fn_t add_sample;
    void *user_data;
} benchmark_app_t;

/* The parts of a frame, in the order of the report */
typedef enum frame_part {
    PART_FRAME,   /* the full time, also the waits. The frame rate comes from it. */
    PART_CPU,     /* the CPU time of the UI thread. It is the sum of the next five parts. */
    PART_CHANGE,  /* the calls of the app: the style module, and LVGL finds the changed areas */
    PART_TIMERS,  /* events, timers and transitions */
    PART_LAYOUT,  /* the layout of LVGL */
    PART_DRAW,    /* LVGL makes draw tasks, and the renderer records the commands */
    PART_DRIVER,  /* the Vulkan calls that submit, present and wait */
    PART_THREADS, /* the CPU time of all threads, also those of the driver */
    PART_GPU,     /* the time of the GPU */
    PART_COUNT
} frame_part_t;

extern const char *const frame_part_keys[PART_COUNT];

typedef struct benchmark_case {
    const char *key;
    const char *name; /* for the report */
    bool draws;       /* false: no frame occurs, and the case has only the part PART_CPU. */
    uint32_t divisor; /* A slow case runs only this part of the frames, for example 10 for one tenth. */
    emp_result_t (*change)(benchmark_app_t *app, uint32_t frame);
} benchmark_case_t;

enum { CASE_COUNT = 5, FRAMES_MAX = VULKAN_TIMER_FRAMES_MAX };

extern const benchmark_case_t benchmark_cases[CASE_COUNT];

/* The benchmark then draws each frame itself, and LVGL does not. It also replaces the clock of LVGL: each frame is 16 ms
 * after the last one, thus each run draws the same images. */
void benchmark_take_control(lv_display_t *display);

/* Draws one frame without a measurement. */
emp_result_t benchmark_draw(benchmark_app_t *app);

/* Runs a case. all_frames is 1 to FRAMES_MAX, before the divisor of the case. Returns
 * EMP_ERROR_SYSTEM if the system did not show each frame. */
emp_result_t benchmark_run_case(benchmark_app_t *app, const benchmark_case_t *used_case, uint32_t all_frames);

enum { NEW_BUTTONS = 1000 };

/* Measures how long the app needs for NEW_BUTTONS new buttons, and for their first layout. It deletes them again. */
emp_result_t benchmark_run_buttons(benchmark_app_t *app, uint32_t rounds);

#endif
