/* The Vulkan library of the benchmark changes nothing for the app, and the validation layers accept its commands. */

#include "../vulkan_timer.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <SDL3/SDL.h>

#include <stdlib.h>

enum { FRAMES = 200 /* more than the library has places for timestamps */ };

static uint64_t count_calls(void)
{
    static uint64_t calls;
    calls++;
    return calls;
}

/* The library measures the parts of the start. All times come from one clock, thus their order is known. */
static void check_start_times(const vulkan_timer_t *timer, uint64_t before)
{
    const uint64_t after = SDL_GetTicksNS();
    emp_check(timer->first_call > before, "the library knows the first call");
    emp_check(timer->device_made > timer->first_call && timer->device_made < after, "the device comes after it");
    emp_check(timer->pipeline_time > 0U && timer->pipeline_time < after - timer->device_made,
              "the pipelines are a part of the time after the device");
    emp_check(timer->first_present == 0U, "a windowless app gives no image to a window");
}

static vulkan_timer_t *load_timer(void)
{
    const char *path = getenv("BENCHMARK_TEST_VULKAN_TIMER");
    emp_check(path != NULL, "CTest gives the path of the library");
    SDL_SharedObject *library = path != NULL ? SDL_LoadObject(path) : NULL;
    const vulkan_timer_fn_t get_timer =
        library != NULL ? (vulkan_timer_fn_t)SDL_LoadFunction(library, "benchmark_vulkan_timer") : NULL;
    emp_check(get_timer != NULL && SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, path), "the library loads");
    return get_timer != NULL ? get_timer() : NULL;
}

int main(void)
{
    vulkan_timer_t *timer = load_timer();
    if (timer == NULL) {
        return emp_check_exit_code();
    }
    timer->collect(); /* It has no effect before the start. */
    timer->clock = count_calls;
    timer->wall_clock = SDL_GetTicksNS;
    const uint64_t before = SDL_GetTicksNS();
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    for (uint32_t i = 0; i < FRAMES; i++) {
        timer->frame = i;
        lv_obj_set_pos(box, (int32_t)(i % 50U), 0);
        emp_check(emp_test_run(20) == EMP_OK, "the app draws a frame");
    }
    timer->collect();
    emp_check(timer->call_time > 0U, "the library measures the calls");
    check_start_times(timer, before); /* The frames used each pipeline that they need. */
    if (timer->has_gpu_time) {
        uint32_t measured = 0;
        for (uint32_t i = 0; i < FRAMES; i++) {
            measured += timer->gpu_time[i] > 0U ? 1U : 0U;
        }
        emp_check(measured == FRAMES, "each frame has a GPU time");
    }
    emp_check(!timer->has_window, "a windowless app has no present mode");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(!timer->has_gpu_time, "the library released its objects");
    return emp_check_exit_code();
}
