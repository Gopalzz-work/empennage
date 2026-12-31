/* A Vulkan library that measures the renderer. It gives all calls to the Vulkan library of the system.
 * - It puts two timestamps into each command buffer, thus the benchmark knows the time that the GPU needs.
 * - It measures the calls that give work to the GPU or wait for it.
 * - It measures the parts of the start: the first call, the device, the pipelines and the first image.
 * The benchmark also runs without this library. The report then does not have these values. */

#ifndef BENCHMARK_VULKAN_TIMER_H
#define BENCHMARK_VULKAN_TIMER_H

#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif

#include <stdbool.h>
#include <stdint.h>
#include <vulkan/vulkan_core.h>

enum { VULKAN_TIMER_FRAMES_MAX = 1000 };

typedef struct vulkan_timer {
    /* The program writes these members. */
    uint64_t (*clock)(void); /* nanoseconds. NULL: the library does not measure the calls. */
    uint64_t (*wall_clock)(void); /* nanoseconds, never 0. NULL: the library does not measure the parts of the start. */
    uint32_t frame;          /* The next command buffers belong to this frame. From VULKAN_TIMER_FRAMES_MAX, the library
                              * does not keep their time. */

    /* The library adds to these members. The program sets them to 0. */
    uint64_t call_time;                          /* in the calls that submit, present and wait, nanoseconds */
    uint32_t presents;                           /* the images that a window got */
    uint64_t gpu_time[VULKAN_TIMER_FRAMES_MAX];  /* nanoseconds. It is complete after collect. */

    uint64_t pipeline_time;                      /* in the calls that make shaders, layouts and pipelines, of wall_clock */

    /* The library writes these times of wall_clock if the member is 0. */
    uint64_t first_call;    /* before the first call of a Vulkan function */
    uint64_t device_made;   /* after the first device was made */
    uint64_t first_present; /* before the first call that gives an image to a window */

    /* The library writes these members. */
    bool has_gpu_time;             /* The queue of the app has timestamps. */
    bool has_window;               /* A window showed an image. present_mode is then valid. */
    VkPresentModeKHR present_mode; /* of the newest window */

    /* Waits for the GPU and completes gpu_time. */
    void (*collect)(void);
} vulkan_timer_t;

/* The library exports this function as "benchmark_vulkan_timer". */
typedef vulkan_timer_t *(*vulkan_timer_fn_t)(void);

#endif
