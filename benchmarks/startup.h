/* The parts of the time until the first image. */

#ifndef BENCHMARK_STARTUP_H
#define BENCHMARK_STARTUP_H

#include "cases.h"

#include <stdint.h>

/* The times of one start, in the order in which they occur. All values are times of SDL_GetTicksNS. */
typedef struct startup_times {
    uint64_t begin;       /* the start of main */
    uint64_t sdl_begin;   /* before the start of SDL3 */
    uint64_t sdl_end;     /* after it */
    uint64_t first_call;  /* the first call of a Vulkan function. 0: the library that measures Vulkan is missing. */
    uint64_t device_made; /* The Vulkan device exists. 0: as first_call. */
    uint64_t started;     /* the end of emp_start */
    uint64_t opened;      /* The window is open. */
    uint64_t created;     /* The widgets exist. */
    uint64_t placed;      /* The widgets have their positions. */
    uint64_t presented;   /* before the call that gives the first image to the window. 0: as first_call. */
    uint64_t shown;       /* The GPU completed the first image. */
    uint64_t pipelines;   /* the duration of all calls that make pipelines, between device_made and started */
} startup_times_t;

/* Adds a sample for the full time, for each step and for each part of the steps "start" and "image". The parts of a step
 * follow each other without a gap, thus their sum is the time of the step. Without the library that measures Vulkan,
 * the parts that need it have no sample. */
void startup_add_samples(const startup_times_t *times, sample_fn_t add_sample, void *user_data);

#endif
