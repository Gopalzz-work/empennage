#include "app.h"
#include "cases.h"
#include "computer.h"
#include "startup.h"

#include <emp_internal/input.h>
#include <emp_internal/platform.h>
#include <empennage/empennage.h>

#include <SDL3/SDL.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

static int fail(const char *action, emp_result_t result)
{
    (void)fprintf(stderr, "The benchmark could not %s: %s.\n", action, emp_result_text(result));
    return EXIT_FAILURE;
}

static void write_sample(const char *key, double value, void *user_data)
{
    (void)user_data;
    (void)printf("sample %s %.6f\n", key, value);
}

static void write_memory(const char *key)
{
    const uint64_t bytes = computer_private_memory();
    if (bytes > 0U) {
        write_sample(key, (double)bytes / (1024.0 * 1024.0), NULL);
    }
}

/* --- Vulkan library --- */

/* Selects the library that measures the renderer. Returns NULL if it is missing. The app then uses the library of the
 * system. */
static vulkan_timer_t *load_timer(void)
{
    char path[1024];
    const char *folder = SDL_GetBasePath();
    const int length = SDL_snprintf(path, sizeof(path), "%s%s", folder != NULL ? folder : "", BENCHMARK_VULKAN_TIMER);
    if (length < 0 || (size_t)length >= sizeof(path)) {
        return NULL;
    }
    SDL_SharedObject *library = SDL_LoadObject(path);
    const vulkan_timer_fn_t get_timer =
        library != NULL ? (vulkan_timer_fn_t)SDL_LoadFunction(library, "benchmark_vulkan_timer") : NULL;
    /* The hint has a different priority than SDL_VULKAN_LIBRARY in the environment. Both must name the same library. */
    if (get_timer == NULL || !SDL_SetHintWithPriority(SDL_HINT_VULKAN_LIBRARY, path, SDL_HINT_OVERRIDE)) {
        (void)fprintf(stderr, "The library %s is missing. The report has no GPU time.\n", BENCHMARK_VULKAN_TIMER);
        return NULL;
    }
    vulkan_timer_t *timer = get_timer();
    timer->clock = computer_thread_time;
    timer->wall_clock = SDL_GetTicksNS;
    timer->frame = VULKAN_TIMER_FRAMES_MAX;
    return timer;
}

static const char *present_mode_name(const vulkan_timer_t *timer)
{
    if (timer == NULL || !timer->has_window) {
        return "immediate requested, the active mode is not available";
    }
    switch (timer->present_mode) {
    case VK_PRESENT_MODE_IMMEDIATE_KHR:
        return "immediate, vertical sync is off";
    case VK_PRESENT_MODE_FIFO_KHR:
        return "FIFO, vertical sync is on";
    default:
        return "unknown";
    }
}

/* --- Window --- */

/* The user must not close the window or change the hover states during the measurement. */
static bool keep_open(emp_window_t *window, void *user_data)
{
    (void)window;
    (void)user_data;
    return false;
}

static bool ignore_input(emp_window_t *window, const emp_input_t *input)
{
    (void)window;
    (void)input;
    return true;
}

/* emp_start also starts SDL3. The benchmark does it first, thus it knows the time. emp_start then finds that SDL3 runs. */
static void start_sdl(startup_times_t *times)
{
    static const char *const hints[][2] = {
        /* The window must not take the keyboard focus from the user. */
        {SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0"},
        /* SDL3 reads these two at its start. The values are those of emp_start. */
        {SDL_HINT_NO_SIGNAL_HANDLERS, "1"},
        {SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1"},
    };
    for (size_t i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        (void)SDL_SetHint(hints[i][0], hints[i][1]); /* The benchmark also works without them. */
    }
    times->sdl_begin = SDL_GetTicksNS();
    (void)SDL_InitSubSystem(SDL_INIT_VIDEO); /* After an error, emp_start tries it again and reports the reason. */
    times->sdl_end = SDL_GetTicksNS();
}

static emp_result_t start(benchmark_app_t *app, startup_times_t *times)
{
    start_sdl(times);
    const emp_config_t config = {.renderer = EMP_RENDERER_VULKAN, .subpixel_text = EMP_SUBPIXEL_OFF};
    emp_result_t result = emp_start(&config);
    emp_renderer_info_t info;
    if (result == EMP_OK) {
        result = emp_renderer_info(&info);
    }
    if (result != EMP_OK) {
        return result;
    }
    (void)printf("info gpu %s\ninfo driver %s\ninfo text grayscale\n", info.device, info.driver);
    emp_platform_set_input_filter(ignore_input);
    return app->ui != NULL ? EMP_OK : EMP_ERROR_INVALID_ARGUMENT;
}

static emp_result_t open_window(benchmark_app_t *app, emp_window_t **window)
{
    const emp_window_desc_t desc = {
        .title = "Empennage benchmark",
        .width = SCENE_WIDTH,
        .height = SCENE_HEIGHT,
        .fixed_size = true,
        .present_mode = EMP_PRESENT_IMMEDIATE,
        .on_close = keep_open,
    };
    const emp_result_t result = emp_window_open(&desc, window);
    if (result != EMP_OK) {
        return result;
    }
    app->display = lv_obj_get_display(emp_window_screen(*window));
    app->has_window = true;
    benchmark_take_control(app->display);
    return EMP_OK;
}

static bool write_window(const benchmark_app_t *app)
{
    const double scale = (double)emp_display_scale(app->display);
    const int32_t width = lv_display_get_horizontal_resolution(app->display);
    const int32_t height = lv_display_get_vertical_resolution(app->display);
    (void)printf("info window %" PRId32 " x %" PRId32 " pixels, scale %.2f\n", width, height, scale);
    (void)printf("info present %s\n", present_mode_name(app->timer));
    if (width != (int32_t)SDL_lround((double)SCENE_WIDTH * scale) ||
        height != (int32_t)SDL_lround((double)SCENE_HEIGHT * scale)) {
        (void)fprintf(stderr, "The system does not permit a window of %d x %d logical pixels.\n", (int)SCENE_WIDTH,
                      (int)SCENE_HEIGHT);
        return false;
    }
    if (app->timer != NULL && app->timer->present_mode == VK_PRESENT_MODE_FIFO_KHR) {
        (void)fprintf(stderr, "The system has no present mode without vertical sync.\n");
        return false;
    }
    return true;
}

/* --- Run --- */

static emp_result_t create_scene(benchmark_app_t *app, emp_window_t *window)
{
    const emp_result_t result = app->ui->start(app->display);
    return result == EMP_OK ? app->ui->create(emp_window_screen(window), &app->scene) : result;
}

/* Draws the first image and waits until the GPU completed it. */
static emp_result_t show_image(benchmark_app_t *app, startup_times_t *times)
{
    lv_obj_update_layout(app->scene.page); /* The frame then finds no new layout. */
    times->placed = SDL_GetTicksNS();
    if (app->timer != NULL) {
        app->timer->first_present = 0;
    }
    const emp_result_t result = benchmark_draw(app);
    if (app->timer != NULL) {
        app->timer->collect();
        times->presented = app->timer->first_present;
    }
    times->shown = SDL_GetTicksNS();
    return result;
}

/* Measures the time until the first image is in the window. */
static emp_result_t show_scene(benchmark_app_t *app, uint64_t start_time)
{
    startup_times_t times = {.begin = start_time};
    emp_result_t result = start(app, &times);
    times.started = SDL_GetTicksNS();
    if (app->timer != NULL) {
        times.first_call = app->timer->first_call;
        times.device_made = app->timer->device_made;
        times.pipelines = app->timer->pipeline_time;
    }
    emp_window_t *window = NULL;
    if (result == EMP_OK) {
        result = open_window(app, &window);
    }
    times.opened = SDL_GetTicksNS();
    if (result == EMP_OK) {
        result = create_scene(app, window);
    }
    times.created = SDL_GetTicksNS();
    if (result == EMP_OK) {
        result = show_image(app, &times);
    }
    if (result == EMP_OK) {
        startup_add_samples(&times, write_sample, NULL);
    }
    return result;
}

static int run(benchmark_app_t *app, uint32_t frames, uint64_t start_time)
{
    enum { BUTTON_ROUNDS = 5 };
    emp_result_t result = show_scene(app, start_time);
    if (result != EMP_OK) {
        return fail("start", result);
    }
    write_memory("memory.start");
    if (!write_window(app)) {
        return EXIT_FAILURE;
    }
    for (size_t i = 0; i < CASE_COUNT; i++) {
        result = benchmark_run_case(app, &benchmark_cases[i], frames);
        if (result != EMP_OK) {
            return fail("show each frame. Do not minimize the window and do not lock the screen", result);
        }
    }
    write_memory("memory.end");
    lv_obj_delete(app->scene.page);
    app->scene.page = NULL;
    result = benchmark_run_buttons(app, BUTTON_ROUNDS);
    return result == EMP_OK ? EXIT_SUCCESS : fail("make the buttons", result);
}

int benchmark_run_app(const scene_ui_t *ui, uint32_t frames, uint64_t start_time)
{
    static benchmark_app_t app;
    if (!computer_start_clocks()) {
        return fail("read the CPU time", EMP_ERROR_SYSTEM);
    }
    const uint64_t clock_time = SDL_GetTicksNS() - start_time; /* It is not a part of the startup time. */
    app = (benchmark_app_t){.ui = ui, .add_sample = write_sample, .timer = load_timer()};
    int exit_code = run(&app, frames, start_time + clock_time);
    if (app.has_window) {
        lv_obj_delete(app.scene.page); /* It uses the styles. NULL: run deleted it already. */
        ui->stop();
    }
    const emp_result_t result = emp_stop();
    if (result != EMP_OK && exit_code == EXIT_SUCCESS) {
        exit_code = fail("stop", result);
    }
    SDL_Quit(); /* emp_stop does not stop SDL3, because start_sdl started it. */
    return exit_code;
}
