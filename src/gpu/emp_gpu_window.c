/* The image of a target in a window of the system.
 *
 * The target has its own image, and a frame draws only the changed areas into it. A window shows the images of its
 * swapchain in turn, thus each of them has the content of an older frame. For this reason each image has a list of the
 * areas that changed after the window got it. A frame copies only these areas, and the other pixels are correct already.
 * A new swapchain gets all pixels from the image of the target, thus LVGL does not draw the widgets again. */

#include "gpu_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/vulkan_surface.h>

enum {
    AREAS_MAX = 32,    /* the areas that one image can remember. With more changes, it gets all pixels. */
    IMAGES_MAX = 16,   /* the images of a swapchain. Drivers have 2 to 5. */
    FORMATS_MAX = 128, /* the formats of a surface */
    MODES_MAX = 16,    /* the present modes of a surface */
    TRIES_MAX = 3,     /* the new swapchains in one frame. The size can change again at any time. */
    LOSSES_MAX = 3,    /* the lost surfaces one after the other that are not an error */
    /* nanoseconds */
    WAIT_MAX = 100 * 1000 * 1000, /* A monitor with 24 Hz shows two frames in this time. */
    SIGNAL_TIME = 2 * 1000 * 1000,   /* A driver can need this time to say that an image is free. */
    LOST_WAIT_MAX = 20 * 1000 * 1000 /* After a driver reset, the driver can forget to say it. */
};

/* An image of the swapchain */
typedef struct window_image {
    emp_gpu_image_t image; /* It has no view and no memory of its own. */
    VkSemaphore drawn;     /* The window waits for it. Each image has its own, because a frame can get an image before the
                            * window used the semaphore of the frame before it. */
    VkRect2D areas[AREAS_MAX]; /* the areas that changed after the window got the image */
    uint32_t area_count;
    bool all_changed;
} window_image_t;

struct emp_gpu_window {
    emp_window_t *window;
    VkSurfaceKHR surface;
    VkFormat format;
    VkPresentModeKHR mode;
    VkSwapchainKHR swapchain; /* VK_NULL_HANDLE: there is none yet. */
    uint32_t width;           /* the size of the window at the time of the swapchain */
    uint32_t height;
    bool out_of_date; /* The next frame makes a new swapchain. */
    bool behind;      /* The window shows an older image. */
    bool blocked;     /* The system gave no image in time. The next tries do not wait. */
    /* Vulkan can return an image that the window still shows. It signals the fence when the image is free. A submission does
     * not wait for the image, because the later submissions of the other windows would then also wait. */
    VkFence is_free;
    bool pending; /* Vulkan returned the image current, but the fence has no signal yet. */
    bool is_open;        /* The window had a surface. */
    bool surface_lost;   /* The next frame makes a new surface. */
    unsigned int losses; /* the lost surfaces and the failed new ones since the window got its last image */
    window_image_t images[IMAGES_MAX];
    uint32_t image_count;
    uint32_t current; /* the image that the frame got */
};

/* The UI thread draws all windows. It waits for the image of a window only if this is the one window. */
static size_t window_count;

/* --- Properties of the surface --- */

/* As emp_gpu_check. If an open window lost its surface, the caller can try again with a new one. */
static emp_result_t check_surface(emp_gpu_window_t *window, VkResult result, const char *function)
{
    if (result != VK_ERROR_SURFACE_LOST_KHR || !window->is_open) {
        return emp_gpu_check(result, function);
    }
    emp_log(EMP_LOG_WARNING, "A window lost its Vulkan surface (%s). It gets a new one.", function);
    window->surface_lost = true;
    window->out_of_date = true;
    window->losses++;
    return EMP_ERROR_GPU;
}

static VkFormatFeatureFlags format_features(VkFormat format)
{
    VkFormatProperties properties;
    emp_vk.GetPhysicalDeviceFormatProperties(emp_gpu_device()->physical_device, format, &properties);
    return properties.optimalTilingFeatures;
}

/* The image of the target contains sRGB values, but its format does not say this. The window needs a format of the same
 * kind. With an sRGB format, the copy would change the colors. */
static emp_result_t select_format(emp_gpu_window_t *window)
{
    VkSurfaceFormatKHR formats[FORMATS_MAX];
    uint32_t count = FORMATS_MAX;
    const emp_result_t result = check_surface(
        window,
        emp_vk.GetPhysicalDeviceSurfaceFormatsKHR(emp_gpu_device()->physical_device, window->surface, &count, formats),
        "vkGetPhysicalDeviceSurfaceFormatsKHR");
    if (result != EMP_OK) {
        return result;
    }
    const bool is_source = (format_features(EMP_GPU_TARGET_FORMAT) & VK_FORMAT_FEATURE_BLIT_SRC_BIT) != 0U;
    for (uint32_t i = 0; i < count && is_source; i++) {
        const VkFormat format = formats[i].format;
        if ((format == VK_FORMAT_B8G8R8A8_UNORM || format == VK_FORMAT_R8G8B8A8_UNORM) &&
            formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR &&
            (format_features(format) & VK_FORMAT_FEATURE_BLIT_DST_BIT) != 0U) {
            window->format = format;
            return EMP_OK;
        }
    }
    emp_log(emp_log_failure_level(), "The GPU cannot show the image in a window: the window has no format with 8 bits for each "
                           "color and without a conversion of the colors.");
    return EMP_ERROR_NOT_SUPPORTED;
}

/* Vulkan guarantees only the use as a color attachment. All known drivers also permit the copy. */
static emp_result_t check_copy(emp_gpu_window_t *window)
{
    VkSurfaceCapabilitiesKHR capabilities;
    const emp_result_t result =
        check_surface(window,
                      emp_vk.GetPhysicalDeviceSurfaceCapabilitiesKHR(emp_gpu_device()->physical_device,
                                                                     window->surface, &capabilities),
                      "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
    if (result == EMP_OK && (capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) == 0U) {
        emp_log(emp_log_failure_level(), "The GPU cannot show the image in a window: it cannot copy to the images of a swapchain.");
        return EMP_ERROR_NOT_SUPPORTED;
    }
    return result;
}

static emp_result_t select_mode(emp_gpu_window_t *window)
{
    static const VkPresentModeKHR modes[] = {
        [EMP_PRESENT_VSYNC] = VK_PRESENT_MODE_FIFO_KHR, /* Each system has this mode. */
        [EMP_PRESENT_LATEST] = VK_PRESENT_MODE_MAILBOX_KHR,
        [EMP_PRESENT_IMMEDIATE] = VK_PRESENT_MODE_IMMEDIATE_KHR,
    };
    window->mode = modes[EMP_PRESENT_VSYNC];
    const VkPresentModeKHR wanted = modes[emp_window_present_mode(window->window)];
    if (wanted == window->mode) {
        return EMP_OK;
    }
    VkPresentModeKHR available[MODES_MAX];
    uint32_t count = MODES_MAX;
    const emp_result_t result =
        check_surface(window,
                      emp_vk.GetPhysicalDeviceSurfacePresentModesKHR(emp_gpu_device()->physical_device, window->surface,
                                                                     &count, available),
                      "vkGetPhysicalDeviceSurfacePresentModesKHR");
    if (result != EMP_OK) {
        return result;
    }
    for (uint32_t i = 0; i < count; i++) {
        if (available[i] == wanted) {
            window->mode = wanted;
            return EMP_OK;
        }
    }
    emp_log(EMP_LOG_WARNING, "The system does not have the present mode of the window. It uses EMP_PRESENT_VSYNC.");
    return EMP_OK;
}

/* --- Swapchain --- */

static emp_result_t create_semaphore(VkSemaphore *semaphore)
{
    const VkSemaphoreCreateInfo info = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    return emp_gpu_check(emp_vk.CreateSemaphore(emp_gpu_device()->device, &info, NULL, semaphore), "vkCreateSemaphore");
}

/* The window must not use the swapchain. The caller calls emp_gpu_queue_wait first: the present operations of the queue
 * are then complete for vkDeviceWaitIdle, and the window has its own references to their semaphores (Vulkan specification,
 * vkQueuePresentKHR). */
static void destroy_swapchain(emp_gpu_window_t *window)
{
    const VkDevice device = emp_gpu_device()->device;
    if (window->pending) {
        /* Vulkan must not use the fence. After the time limit, the window shows no images and does not signal it. */
        const uint64_t limit = emp_gpu_is_lost() ? (uint64_t)LOST_WAIT_MAX : (uint64_t)WAIT_MAX;
        (void)emp_vk.WaitForFences(device, 1, &window->is_free, VK_TRUE, limit);
        window->pending = false;
    }
    emp_vk.DestroyFence(device, window->is_free, NULL); /* Vulkan ignores VK_NULL_HANDLE. */
    window->is_free = VK_NULL_HANDLE;
    for (uint32_t i = 0; i < window->image_count; i++) {
        emp_vk.DestroySemaphore(device, window->images[i].drawn, NULL);
        window->images[i] = (window_image_t){0};
    }
    window->image_count = 0;
    emp_vk.DestroySwapchainKHR(device, window->swapchain, NULL);
    window->swapchain = VK_NULL_HANDLE;
}

/* Gets the images of the new swapchain, and makes the fence and the semaphores. */
static emp_result_t prepare_images(emp_gpu_window_t *window, VkExtent2D extent)
{
    VkImage images[IMAGES_MAX];
    uint32_t count = IMAGES_MAX;
    const VkResult got = emp_vk.GetSwapchainImagesKHR(emp_gpu_device()->device, window->swapchain, &count, images);
    emp_result_t result = emp_gpu_check(got, "vkGetSwapchainImagesKHR");
    if (result == EMP_OK && got == VK_INCOMPLETE) {
        emp_log(EMP_LOG_ERROR, "The swapchain has more than %d images.", (int)IMAGES_MAX);
        result = EMP_ERROR_LIMIT_REACHED;
    }
    if (result == EMP_OK) {
        const VkFenceCreateInfo info = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        result = emp_gpu_check(emp_vk.CreateFence(emp_gpu_device()->device, &info, NULL, &window->is_free),
                               "vkCreateFence");
    }
    for (uint32_t i = 0; i < count && result == EMP_OK; i++) {
        window->images[i] = (window_image_t){
            .image =
                {
                    .image = images[i],
                    .width = extent.width,
                    .height = extent.height,
                    .format = window->format,
                    .layout = VK_IMAGE_LAYOUT_UNDEFINED,
                },
            .all_changed = true,
        };
        window->image_count = i + 1U;
        result = create_semaphore(&window->images[i].drawn);
    }
    return result;
}

static uint32_t clamp(uint32_t value, uint32_t min, uint32_t max)
{
    const uint32_t low = value < min ? min : value;
    return low > max ? max : low;
}

static emp_result_t create_swapchain(emp_gpu_window_t *window, const VkSurfaceCapabilitiesKHR *capabilities,
                                     VkExtent2D extent, VkSwapchainKHR *swapchain)
{
    const uint32_t max_count = capabilities->maxImageCount != 0U ? capabilities->maxImageCount : IMAGES_MAX;
    const VkCompositeAlphaFlagsKHR alpha = capabilities->supportedCompositeAlpha;
    const VkSwapchainCreateInfoKHR info = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = window->surface,
        .minImageCount = clamp(capabilities->minImageCount + 1U, 0, max_count), /* The app then waits less. */
        .imageFormat = window->format,
        .imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
        .imageExtent = extent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .preTransform = capabilities->currentTransform,
        .compositeAlpha = (alpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) != 0U
                              ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
                              : (VkCompositeAlphaFlagBitsKHR)(alpha & (~alpha + 1U)), /* the first one */
        .presentMode = window->mode,
        /* An image keeps all its pixels, also those that a different window covers. A later frame needs them. */
        .clipped = VK_FALSE,
        .oldSwapchain = window->swapchain,
    };
    return check_surface(window, emp_vk.CreateSwapchainKHR(emp_gpu_device()->device, &info, NULL, swapchain),
                         "vkCreateSwapchainKHR");
}

/* Makes a swapchain for the current size of the surface. If the surface has no size, out_of_date stays true. */
static emp_result_t replace_swapchain(emp_gpu_window_t *window, uint32_t width, uint32_t height)
{
    window->out_of_date = true;
    VkSurfaceCapabilitiesKHR capabilities;
    emp_result_t result =
        check_surface(window,
                      emp_vk.GetPhysicalDeviceSurfaceCapabilitiesKHR(emp_gpu_device()->physical_device,
                                                                     window->surface, &capabilities),
                      "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
    if (result != EMP_OK) {
        return result;
    }
    VkExtent2D extent = capabilities.currentExtent;
    if (extent.width == UINT32_MAX) { /* The swapchain selects the size of the window, for example on Wayland. */
        extent.width = clamp(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        extent.height = clamp(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }
    if (extent.width == 0U || extent.height == 0U) {
        return EMP_OK; /* The window is minimized, and the event for it comes later. */
    }
    result = emp_gpu_queue_wait();
    if (result != EMP_OK) {
        return result;
    }
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    result = create_swapchain(window, &capabilities, extent, &swapchain);
    destroy_swapchain(window); /* Vulkan does not use the old one again, also after an error. */
    window->swapchain = swapchain;
    if (result == EMP_OK) {
        result = prepare_images(window, extent);
    }
    if (result != EMP_OK) {
        destroy_swapchain(window);
        return result;
    }
    window->width = width;
    window->height = height;
    window->out_of_date = false;
    return EMP_OK;
}

/* --- Surface --- */

/* Connects the window to Vulkan. The window has no surface and no swapchain now. */
static emp_result_t make_surface(emp_gpu_window_t *window)
{
    const emp_gpu_device_t *gpu = emp_gpu_device();
    /* The log contains the error of SDL3, which has the name of the Vulkan function. */
    window->surface_lost = emp_window_create_surface(window->window, gpu->instance, &window->surface) != EMP_OK;
    window->losses += window->surface_lost ? 1U : 0U;
    emp_result_t result = window->surface_lost ? EMP_ERROR_GPU : EMP_OK;
    VkBool32 supported = VK_FALSE;
    if (result == EMP_OK) {
        result = check_surface(window,
                               emp_vk.GetPhysicalDeviceSurfaceSupportKHR(gpu->physical_device, gpu->queue_family,
                                                                         window->surface, &supported),
                               "vkGetPhysicalDeviceSurfaceSupportKHR");
    }
    if (result == EMP_OK && supported != VK_TRUE) {
        emp_log(emp_log_failure_level(), "The GPU cannot show images in this window.");
        result = EMP_ERROR_NOT_SUPPORTED;
    }
    if (result == EMP_OK) {
        result = check_copy(window);
    }
    if (result == EMP_OK) {
        result = select_format(window);
    }
    if (result == EMP_OK) {
        result = select_mode(window);
    }
    return result;
}

/* Waits for the GPU. The surface can be missing. */
static void destroy_surface(emp_gpu_window_t *window)
{
    (void)emp_gpu_queue_wait(); /* After an error, the GPU does not use the objects. */
    destroy_swapchain(window);
    if (window->surface != VK_NULL_HANDLE) {
        emp_vk.DestroySurfaceKHR(emp_gpu_device()->instance, window->surface, NULL);
    }
    window->surface = VK_NULL_HANDLE;
}

/* --- Create and destroy --- */

emp_result_t emp_gpu_window_create(emp_window_t *window, emp_gpu_window_t **created)
{
    *created = NULL;
    emp_gpu_window_t *made = emp_alloc_zeroed(1, sizeof(*made));
    if (made == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    window_count++;
    made->window = window;
    made->out_of_date = true;
    const emp_result_t result = make_surface(made);
    if (result != EMP_OK) {
        emp_gpu_window_destroy(made);
        return result;
    }
    made->is_open = true;
    *created = made;
    return EMP_OK;
}

void emp_gpu_window_destroy(emp_gpu_window_t *window)
{
    if (window == NULL) {
        return;
    }
    destroy_surface(window);
    emp_free(window);
    window_count--;
}

/* --- Frames --- */

static bool contains(const VkRect2D *outer, const VkRect2D *inner)
{
    return outer->offset.x <= inner->offset.x && outer->offset.y <= inner->offset.y &&
           outer->offset.x + (int32_t)outer->extent.width >= inner->offset.x + (int32_t)inner->extent.width &&
           outer->offset.y + (int32_t)outer->extent.height >= inner->offset.y + (int32_t)inner->extent.height;
}

static void add_area(window_image_t *image, const VkRect2D *area)
{
    if (image->all_changed) {
        return;
    }
    for (uint32_t i = 0; i < image->area_count; i++) {
        if (contains(&image->areas[i], area)) { /* An animation often changes the same area again. */
            return;
        }
    }
    if (image->area_count == AREAS_MAX) {
        image->all_changed = true;
        return;
    }
    image->areas[image->area_count] = *area;
    image->area_count++;
}

void emp_gpu_window_add_areas(emp_gpu_window_t *window, const VkRect2D *changed, uint32_t changed_count)
{
    for (uint32_t i = 0; i < window->image_count; i++) {
        for (uint32_t k = 0; k < changed_count; k++) {
            add_area(&window->images[i], &changed[k]);
        }
    }
}

/* Makes a new surface and a new swapchain if this is necessary. */
static emp_result_t prepare_swapchain(emp_gpu_window_t *window, uint32_t width, uint32_t height)
{
    if (window->surface_lost) {
        destroy_surface(window);
        const emp_result_t result = make_surface(window);
        if (result != EMP_OK) {
            return result;
        }
    }
    const bool is_correct = !window->out_of_date && window->width == width && window->height == height;
    return is_correct ? EMP_OK : replace_swapchain(window, width, height);
}

/* Waits until the window does not use the current image. After the time limit, the image stays pending. */
static emp_result_t wait_for_image(emp_gpu_window_t *window, uint64_t limit)
{
    const VkDevice device = emp_gpu_device()->device;
    const VkResult result = emp_vk.WaitForFences(device, 1, &window->is_free, VK_TRUE, limit);
    if (result != VK_SUCCESS) {
        return emp_gpu_check(result, "vkWaitForFences"); /* VK_TIMEOUT is not an error. */
    }
    window->pending = false;
    return emp_gpu_check(emp_vk.ResetFences(device, 1, &window->is_free), "vkResetFences");
}

/* Asks the swapchain for an image. If out_of_date is then true, the caller makes a new swapchain and tries again. */
static emp_result_t get_image(emp_gpu_window_t *window, bool *acquired)
{
    const uint64_t limit = !window->blocked && window_count == 1U ? (uint64_t)WAIT_MAX : 0U;
    const uint64_t signal_limit = !window->blocked && limit == 0U ? (uint64_t)SIGNAL_TIME : limit;
    if (!window->pending) {
        const VkResult result = emp_vk.AcquireNextImageKHR(emp_gpu_device()->device, window->swapchain, limit,
                                                           VK_NULL_HANDLE, window->is_free, &window->current);
        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            window->out_of_date = true;
            return EMP_OK;
        }
        if (result < VK_SUCCESS) {
            return check_surface(window, result, "vkAcquireNextImageKHR");
        }
        /* A suboptimal swapchain shows the correct image. If the size is the reason, the window gets an event. */
        window->pending = result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR;
    }
    const bool has_image = window->pending;
    const emp_result_t result = has_image ? wait_for_image(window, signal_limit) : EMP_OK;
    *acquired = has_image && !window->pending && result == EMP_OK;
    window->blocked = !*acquired;
    window->behind = !*acquired;
    return result;
}

emp_result_t emp_gpu_window_acquire(emp_gpu_window_t *window, bool *acquired)
{
    *acquired = false;
    window->behind = false;
    uint32_t width = 0;
    uint32_t height = 0;
    emp_window_pixel_size(window->window, &width, &height);
    if (width == 0U || height == 0U) {
        window->blocked = false; /* The window draws all again when the user can see it. */
        return EMP_OK;
    }
    for (int i = 0; i < TRIES_MAX; i++) {
        emp_result_t result = prepare_swapchain(window, width, height);
        if (result == EMP_OK && window->out_of_date) {
            return EMP_OK; /* The window is minimized. */
        }
        if (result == EMP_OK) {
            result = get_image(window, acquired);
        }
        if (result != EMP_OK && !window->surface_lost) {
            return result;
        }
        if (result == EMP_OK && !window->out_of_date) {
            return EMP_OK;
        }
    }
    window->behind = true;
    return window->losses < LOSSES_MAX ? EMP_OK : EMP_ERROR_GPU;
}

/* Returns the part of the area that is in both images. */
static VkRect2D clip_area(const VkRect2D *area, const emp_gpu_image_t *source, const emp_gpu_image_t *destination)
{
    const uint32_t width = source->width < destination->width ? source->width : destination->width;
    const uint32_t height = source->height < destination->height ? source->height : destination->height;
    const uint32_t x = (uint32_t)area->offset.x;
    const uint32_t y = (uint32_t)area->offset.y;
    if (x >= width || y >= height) {
        return (VkRect2D){0};
    }
    return (VkRect2D){
        .offset = area->offset,
        .extent = {clamp(area->extent.width, 0, width - x), clamp(area->extent.height, 0, height - y)},
    };
}

/* A blit without a change of the size copies each pixel exactly. It also changes the order of the colors, because most
 * windows have the order blue, green, red. */
static void copy_areas(VkCommandBuffer commands, emp_gpu_image_t *source, window_image_t *image)
{
    const VkRect2D full = {.extent = {source->width, source->height}};
    const VkRect2D *areas = image->all_changed ? &full : image->areas;
    const uint32_t area_count = image->all_changed ? 1U : image->area_count;
    static const VkImageSubresourceLayers color = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1};
    VkImageBlit regions[AREAS_MAX];
    uint32_t count = 0;
    for (uint32_t i = 0; i < area_count; i++) {
        const VkRect2D area = clip_area(&areas[i], source, &image->image);
        if (area.extent.width > 0U && area.extent.height > 0U) {
            const VkOffset3D start = {area.offset.x, area.offset.y, 0};
            const VkOffset3D end = {start.x + (int32_t)area.extent.width, start.y + (int32_t)area.extent.height, 1};
            regions[count] = (VkImageBlit){color, {start, end}, color, {start, end}};
            count++;
        }
    }
    if (count > 0U) {
        emp_gpu_image_use(commands, source, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_BLIT_BIT,
                          VK_ACCESS_2_TRANSFER_READ_BIT);
        emp_gpu_image_use(commands, &image->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_BLIT_BIT,
                          VK_ACCESS_2_TRANSFER_WRITE_BIT);
        emp_vk.CmdBlitImage(commands, source->image, source->layout, image->image.image, image->image.layout, count,
                            regions, VK_FILTER_NEAREST);
    }
}

VkSemaphore emp_gpu_window_copy(emp_gpu_window_t *window, VkCommandBuffer commands, emp_gpu_image_t *source)
{
    emp_assert(window->current < window->image_count, "Vulkan returned an image of the swapchain.");
    window_image_t *image = &window->images[window->current];
    if (image->image.layout == VK_IMAGE_LAYOUT_UNDEFINED) {
        /* The first use. The surface can be larger than the image of the target until the next frame. */
        emp_gpu_image_clear(commands, &image->image);
    }
    copy_areas(commands, source, image);
    image->area_count = 0;
    image->all_changed = false;
    /* The window needs this layout, and the image keeps its content in it. The semaphore makes the writes visible. */
    emp_gpu_image_use(commands, &image->image, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_NONE,
                      VK_ACCESS_2_NONE);
    return image->drawn;
}

emp_result_t emp_gpu_window_present(emp_gpu_window_t *window)
{
    const VkPresentInfoKHR info = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &window->images[window->current].drawn,
        .swapchainCount = 1,
        .pSwapchains = &window->swapchain,
        .pImageIndices = &window->current,
    };
    const VkResult result = emp_vk.QueuePresentKHR(emp_gpu_device()->queue, &info);
    emp_gpu_messages_log();
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        window->out_of_date = true;
        window->behind = true;
        return EMP_OK;
    }
    window->out_of_date = result < VK_SUCCESS;
    window->losses = result >= VK_SUCCESS ? 0U : window->losses;
    const emp_result_t checked = check_surface(window, result, "vkQueuePresentKHR");
    if (window->surface_lost && window->losses < LOSSES_MAX) {
        window->behind = true; /* The next try to show the image makes the new surface. */
        return EMP_OK;
    }
    return checked;
}

void emp_gpu_window_lose_image(emp_gpu_window_t *window)
{
    window->out_of_date = true;
}

bool emp_gpu_window_is_behind(const emp_gpu_window_t *window)
{
    return window->behind;
}
