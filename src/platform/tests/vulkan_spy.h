/* The Vulkan library for tests, which vulkan_spy.c describes */

#ifndef EMP_TEST_VULKAN_SPY_H
#define EMP_TEST_VULKAN_SPY_H

#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <vulkan/vulkan_core.h>

/* The next calls of a Vulkan function return this result. */
typedef struct vulkan_spy_fault {
    VkResult result;
    unsigned int count; /* the number of these calls. UINT_MAX: all calls */
} vulkan_spy_fault_t;

/* One window that shows its images slowly. A different window can then show if it waits for this one. */
typedef struct vulkan_spy_watch {
    VkSwapchainKHR swapchain; /* The test selects it. VK_NULL_HANDLE: none */
    uint32_t period; /* The system gives the next image so many milliseconds after the last one. 0: as the real system */
    bool is_late; /* vkAcquireNextImageKHR returns at once, and the fence gets its signal when the image is free. Some
                   * drivers do this. false: vkAcquireNextImageKHR waits for the image. */
    unsigned int presents; /* The library counts the images that this window got. */
} vulkan_spy_watch_t;

typedef struct vulkan_spy {
    /* The library writes these members. The numbers contain all windows since the start of the program. */
    unsigned int devices;         /* the calls of vkCreateDevice */
    unsigned int textures;        /* the images that a shader can read. The images of windows are not textures. */
    unsigned int buffers;         /* the calls of vkCreateBuffer */
    unsigned int open_buffers;    /* the buffers that exist now */
    unsigned int pipelines;       /* the pipelines that vkCreateGraphicsPipelines made */
    unsigned int pipeline_caches; /* the calls of vkCreatePipelineCache */
    unsigned int cached_pipelines; /* the pipelines that vkCreateGraphicsPipelines made with a cache */
    size_t pipeline_cache_size;   /* the bytes that the last vkCreatePipelineCache got from the app */
    unsigned int submissions;
    unsigned int presents;        /* the images that a window got */
    unsigned int swapchains;      /* the calls of vkCreateSwapchainKHR */
    unsigned int open_swapchains; /* the swapchains that exist now */
    uint64_t copied_pixels;       /* the pixels that vkCmdBlitImage copied. Only the images of windows use this function. */
    uint64_t wait_limit;          /* the time limit of the last vkAcquireNextImageKHR in nanoseconds */
    uint64_t fence_wait_limit;    /* the longest time limit of vkWaitForFences in nanoseconds. The test can write 0. */
    uint32_t present_modes;       /* bit n: the surface supports the VkPresentModeKHR n. */
    VkSwapchainCreateInfoKHR swapchain; /* the description of the newest swapchain, without its pointers */
    VkSwapchainKHR newest_swapchain;
    unsigned int instances;       /* the instances since the start of the program */
    unsigned int open_instances;  /* the instances that exist now */
    unsigned int open_devices;    /* the devices that exist now */
    unsigned int surfaces;        /* the calls of a function that makes a surface */

    /* The test writes these members. */
    vulkan_spy_fault_t acquire; /* VK_TIMEOUT waits until the time limit of the call. */
    vulkan_spy_fault_t present;
    vulkan_spy_fault_t submit;
    vulkan_spy_watch_t watch;
    bool no_size;   /* The surface has the size 0 x 0, as a minimized window on Windows. */
    bool only_fifo; /* The surface has no other present mode. */
    bool only_srgb; /* The surface has only formats that convert the colors. */
    bool no_copy;   /* The images of a swapchain are not the destination of a copy. */

    /* One Vulkan function returns an error, for example "vkCreateImage". The name of each function that makes a surface is
     * "vkCreateSurface". NULL: no function. */
    const char *failing_function;
    vulkan_spy_fault_t failure;
    unsigned int failure_skip; /* the number of calls before the first error */

    bool old_instance;       /* The library supports only Vulkan 1.2. */
    bool no_devices;         /* The system has a Vulkan library, but no device. */
    bool no_graphics;        /* The devices cannot draw. */
    bool cpu_device_first;   /* The first device in the list draws with the CPU. The app must not select it. */
    bool other_driver;       /* All devices have a different version of their driver. */
    const VkPhysicalDeviceType *device_type; /* the type of all devices. NULL: the real type */
} vulkan_spy_t;

/* The library exports this function as "emp_test_vulkan_spy". */
typedef vulkan_spy_t *(*vulkan_spy_fn_t)(void);

/* For a test, in vulkan_spy_loader.c: loads the library and selects it for the next emp_start. Returns NULL after an error. */
vulkan_spy_t *emp_test_open_vulkan_spy(void);

#endif
