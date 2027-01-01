#include "startup.h"

static void add_time(const char *key, uint64_t start, uint64_t end, sample_fn_t add_sample, void *user_data)
{
    add_sample(key, (double)(end - start) / 1e6, user_data);
}

/* "other" has what comes before SDL3, and what comes after the device without the pipelines: the memory of the GPU, the
 * styles and the theme. */
static void add_start_parts(const startup_times_t *times, sample_fn_t add_sample, void *user_data)
{
    add_time("startup.start.sdl", times->sdl_begin, times->sdl_end, add_sample, user_data);
    if (times->first_call == 0U || times->device_made == 0U) {
        return;
    }
    const uint64_t before = times->sdl_begin - times->begin;
    const uint64_t after = times->started - times->device_made - times->pipelines;
    add_time("startup.start.fonts", times->sdl_end, times->first_call, add_sample, user_data);
    add_time("startup.start.device", times->first_call, times->device_made, add_sample, user_data);
    add_time("startup.start.pipelines", 0, times->pipelines, add_sample, user_data);
    add_time("startup.start.other", 0, before + after, add_sample, user_data);
}

static void add_image_parts(const startup_times_t *times, sample_fn_t add_sample, void *user_data)
{
    add_time("startup.image.layout", times->created, times->placed, add_sample, user_data);
    if (times->presented == 0U) {
        return;
    }
    add_time("startup.image.frame", times->placed, times->presented, add_sample, user_data);
    add_time("startup.image.screen", times->presented, times->shown, add_sample, user_data);
}

void startup_add_samples(const startup_times_t *times, sample_fn_t add_sample, void *user_data)
{
    add_time("startup.start", times->begin, times->started, add_sample, user_data);
    add_time("startup.window", times->started, times->opened, add_sample, user_data);
    add_time("startup.create", times->opened, times->created, add_sample, user_data);
    add_time("startup.image", times->created, times->shown, add_sample, user_data);
    add_time("startup.total", times->begin, times->shown, add_sample, user_data);
    add_start_parts(times, add_sample, user_data);
    add_image_parts(times, add_sample, user_data);
}
