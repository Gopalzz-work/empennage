/* The parts of the gpu module that its sources share. */

#ifndef EMP_GPU_PRIVATE_H
#define EMP_GPU_PRIVATE_H

#include <emp_internal/gpu.h>
#include <emp_internal/gpu_heap.h>
#include <emp_internal/gpu_memory.h>

/* --- Vulkan functions, in emp_gpu_functions.c --- */

/* The name of a member is the name of the Vulkan function without "vk". */
typedef struct emp_gpu_functions {
    /* Functions of the library */
    PFN_vkEnumerateInstanceVersion EnumerateInstanceVersion;
    PFN_vkEnumerateInstanceLayerProperties EnumerateInstanceLayerProperties;
    PFN_vkCreateInstance CreateInstance;

    /* Functions of the instance */
    PFN_vkDestroyInstance DestroyInstance;
    PFN_vkEnumeratePhysicalDevices EnumeratePhysicalDevices;
    PFN_vkGetPhysicalDeviceProperties GetPhysicalDeviceProperties;
    PFN_vkGetPhysicalDeviceProperties2 GetPhysicalDeviceProperties2;
    PFN_vkGetPhysicalDeviceFeatures GetPhysicalDeviceFeatures;
    PFN_vkGetPhysicalDeviceQueueFamilyProperties GetPhysicalDeviceQueueFamilyProperties;
    PFN_vkGetPhysicalDeviceMemoryProperties GetPhysicalDeviceMemoryProperties;
    PFN_vkGetPhysicalDeviceFormatProperties GetPhysicalDeviceFormatProperties;
    PFN_vkEnumerateDeviceExtensionProperties EnumerateDeviceExtensionProperties;
    PFN_vkCreateDevice CreateDevice;
    PFN_vkGetDeviceProcAddr GetDeviceProcAddr;

    /* Functions of the instance, only for windows */
    PFN_vkDestroySurfaceKHR DestroySurfaceKHR;
    PFN_vkGetPhysicalDeviceSurfaceSupportKHR GetPhysicalDeviceSurfaceSupportKHR;
    PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR GetPhysicalDeviceSurfaceCapabilitiesKHR;
    PFN_vkGetPhysicalDeviceSurfaceFormatsKHR GetPhysicalDeviceSurfaceFormatsKHR;
    PFN_vkGetPhysicalDeviceSurfacePresentModesKHR GetPhysicalDeviceSurfacePresentModesKHR;

    /* Functions of the instance, only with the validation layer */
    PFN_vkCreateDebugUtilsMessengerEXT CreateDebugUtilsMessengerEXT;
    PFN_vkDestroyDebugUtilsMessengerEXT DestroyDebugUtilsMessengerEXT;

    /* Functions of the device */
    PFN_vkDestroyDevice DestroyDevice;
    PFN_vkGetDeviceQueue GetDeviceQueue;
    PFN_vkDeviceWaitIdle DeviceWaitIdle;
    PFN_vkQueueSubmit2 QueueSubmit2;
    PFN_vkCreateSemaphore CreateSemaphore;
    PFN_vkDestroySemaphore DestroySemaphore;
    PFN_vkWaitSemaphores WaitSemaphores;
    PFN_vkGetSemaphoreCounterValue GetSemaphoreCounterValue;
    PFN_vkCreateCommandPool CreateCommandPool;
    PFN_vkDestroyCommandPool DestroyCommandPool;
    PFN_vkResetCommandPool ResetCommandPool;
    PFN_vkAllocateCommandBuffers AllocateCommandBuffers;
    PFN_vkBeginCommandBuffer BeginCommandBuffer;
    PFN_vkEndCommandBuffer EndCommandBuffer;
    PFN_vkAllocateMemory AllocateMemory;
    PFN_vkFreeMemory FreeMemory;
    PFN_vkMapMemory MapMemory;
    PFN_vkInvalidateMappedMemoryRanges InvalidateMappedMemoryRanges;
    PFN_vkCreateBuffer CreateBuffer;
    PFN_vkDestroyBuffer DestroyBuffer;
    PFN_vkGetBufferMemoryRequirements GetBufferMemoryRequirements;
    PFN_vkBindBufferMemory BindBufferMemory;
    PFN_vkCreateImage CreateImage;
    PFN_vkDestroyImage DestroyImage;
    PFN_vkGetImageMemoryRequirements GetImageMemoryRequirements;
    PFN_vkBindImageMemory BindImageMemory;
    PFN_vkCreateImageView CreateImageView;
    PFN_vkDestroyImageView DestroyImageView;
    PFN_vkCreateSampler CreateSampler;
    PFN_vkDestroySampler DestroySampler;
    PFN_vkCreateDescriptorSetLayout CreateDescriptorSetLayout;
    PFN_vkDestroyDescriptorSetLayout DestroyDescriptorSetLayout;
    PFN_vkCreateDescriptorPool CreateDescriptorPool;
    PFN_vkDestroyDescriptorPool DestroyDescriptorPool;
    PFN_vkAllocateDescriptorSets AllocateDescriptorSets;
    PFN_vkFreeDescriptorSets FreeDescriptorSets;
    PFN_vkUpdateDescriptorSets UpdateDescriptorSets;
    PFN_vkCreateShaderModule CreateShaderModule;
    PFN_vkDestroyShaderModule DestroyShaderModule;
    PFN_vkCreatePipelineLayout CreatePipelineLayout;
    PFN_vkDestroyPipelineLayout DestroyPipelineLayout;
    PFN_vkCreatePipelineCache CreatePipelineCache;
    PFN_vkDestroyPipelineCache DestroyPipelineCache;
    PFN_vkGetPipelineCacheData GetPipelineCacheData;
    PFN_vkCreateGraphicsPipelines CreateGraphicsPipelines;
    PFN_vkDestroyPipeline DestroyPipeline;
    PFN_vkCmdPipelineBarrier2 CmdPipelineBarrier2;
    PFN_vkCmdClearColorImage CmdClearColorImage;
    PFN_vkCmdCopyImageToBuffer CmdCopyImageToBuffer;
    PFN_vkCmdCopyBufferToImage CmdCopyBufferToImage;
    PFN_vkCmdCopyImage CmdCopyImage;
    PFN_vkCmdBlitImage CmdBlitImage;
    PFN_vkCmdBeginRendering CmdBeginRendering;
    PFN_vkCmdEndRendering CmdEndRendering;
    PFN_vkCmdSetViewport CmdSetViewport;
    PFN_vkCmdSetScissor CmdSetScissor;
    PFN_vkCmdBindPipeline CmdBindPipeline;
    PFN_vkCmdBindDescriptorSets CmdBindDescriptorSets;
    PFN_vkCmdBindVertexBuffers CmdBindVertexBuffers;
    PFN_vkCmdPushConstants CmdPushConstants;

    /* Functions of the device, only for windows */
    PFN_vkCreateSwapchainKHR CreateSwapchainKHR;
    PFN_vkDestroySwapchainKHR DestroySwapchainKHR;
    PFN_vkGetSwapchainImagesKHR GetSwapchainImagesKHR;
    PFN_vkAcquireNextImageKHR AcquireNextImageKHR;
    PFN_vkQueuePresentKHR QueuePresentKHR;
    PFN_vkCreateFence CreateFence;
    PFN_vkDestroyFence DestroyFence;
    PFN_vkWaitForFences WaitForFences;
    PFN_vkResetFences ResetFences;
} emp_gpu_functions_t;

extern emp_gpu_functions_t emp_vk;

/* These functions fill emp_vk. A missing function gives EMP_ERROR_NO_VULKAN and a message in the log. windows adds the
 * functions for windows. */
emp_result_t emp_gpu_load_library(void);
emp_result_t emp_gpu_load_instance(VkInstance instance, bool validation, bool windows);
emp_result_t emp_gpu_load_device(VkDevice device, bool windows);

/* Changes a Vulkan result to a result of Empennage. An error goes to the log with the name of the Vulkan function. */
emp_result_t emp_gpu_check(VkResult result, const char *function);

/* Returns true if the content of the objects is lost: Vulkan returned VK_ERROR_DEVICE_LOST, or the GPU did not get recorded
 * commands. No submission is possible until emp_gpu_restart. The other functions of Vulkan still work, thus the caller can
 * destroy its objects (Vulkan specification, "Lost Device"). */
bool emp_gpu_is_lost(void);
void emp_gpu_set_lost(bool lost);

/* Returns the number of errors that emp_gpu_check received. */
uint32_t emp_gpu_error_count(void);

/* --- Messages of the validation layer, in emp_gpu_messages.c --- */

/* The thread that calls it becomes the thread that writes to the log. */
void emp_gpu_messages_start(void);

/* Returns the description of the messenger, which sends the messages to the log. */
VkDebugUtilsMessengerCreateInfoEXT emp_gpu_messenger_info(void);

/* Writes the messages of other threads to the log. The functions that end a frame and that wait for the GPU call it. */
void emp_gpu_messages_log(void);

/* Writes the last messages. Call it after the last Vulkan function. */
void emp_gpu_messages_stop(void);

/* --- Submissions, in emp_gpu_queue.c --- */

emp_result_t emp_gpu_queue_start(void);

/* Waits for the GPU, then destroys the objects of this file. A failed start also calls it. */
void emp_gpu_queue_stop(void);

/* The CPU records one frame while the GPU draws the other frame. */
enum { EMP_GPU_FRAMES_IN_FLIGHT = 2 };

/* Command buffers for one submission at a time. A reset gives an empty command buffer. */
typedef struct emp_gpu_commands {
    VkCommandPool pool;
    VkCommandBuffer buffer;
    uint64_t submission; /* the number of the last submission, or 0 */
} emp_gpu_commands_t;

/* All bytes of commands must be 0. After an error, the caller also calls emp_gpu_commands_destroy. */
emp_result_t emp_gpu_commands_create(emp_gpu_commands_t *commands);

/* Waits until the GPU does not use the commands. */
void emp_gpu_commands_destroy(emp_gpu_commands_t *commands);

/* Waits for the last submission of these commands, then starts to record. */
emp_result_t emp_gpu_commands_begin(emp_gpu_commands_t *commands);

/* Ends the recording and gives the commands to the GPU. A window that shows the result waits for the semaphore drawn.
 * VK_NULL_HANDLE: no window shows it. After each error, the result is EMP_ERROR_GPU_LOST: the commands contain new content
 * and new layouts of images, and the next commands need them. */
emp_result_t emp_gpu_commands_submit(emp_gpu_commands_t *commands, VkSemaphore drawn);

/* Waits until the GPU completed the last submission of these commands. */
emp_result_t emp_gpu_commands_wait(const emp_gpu_commands_t *commands);

/* Waits for all submissions. */
emp_result_t emp_gpu_wait(void);

/* Also waits until no present operation uses its semaphore. */
emp_result_t emp_gpu_queue_wait(void);

/* Returns the number of the last submission, or 0. */
uint64_t emp_gpu_last_submission(void);

/* Writes the number of the last submission that the GPU completed. It does not wait. */
emp_result_t emp_gpu_completed_submission(uint64_t *submission);

/* --- Memory, in emp_gpu_memory.c --- */

/* Reads the memory types of the device. */
void emp_gpu_memory_start(void);

/* A range of one of the large blocks */
typedef struct emp_gpu_memory {
    VkDeviceMemory memory; /* VK_NULL_HANDLE: no range */
    VkDeviceSize offset;
    void *data; /* the address for the CPU. An image does not use it. */
    size_t block;
    emp_gpu_range_t range;
} emp_gpu_memory_t;

emp_result_t emp_gpu_memory_take(const VkMemoryRequirements *requirements, emp_gpu_memory_kind_t kind,
                                 emp_gpu_memory_t *memory);

/* The GPU must not use the memory. */
void emp_gpu_memory_release(emp_gpu_memory_t *memory);

/* Makes the data that the GPU wrote visible to the CPU. Only a range of the kind EMP_GPU_MEMORY_READ needs it. */
emp_result_t emp_gpu_memory_invalidate(const emp_gpu_memory_t *memory);

/* Gives all blocks back to Vulkan. A debug build first writes each range that was not released to the log. */
void emp_gpu_memory_stop(void);

typedef struct emp_gpu_buffer {
    VkBuffer buffer;
    emp_gpu_memory_t memory;
} emp_gpu_buffer_t;

/* Makes a buffer. It does not wait for the GPU and records no commands. Thus the caller can make one at any time, also in
 * a pass and while the GPU uses older buffers. To destroy a buffer, the caller first waits for the GPU.
 * The CPU writes the buffer. If usage is only VK_BUFFER_USAGE_TRANSFER_DST_BIT, the CPU reads the buffer.
 * All bytes of buffer must be 0. After an error, the caller also calls emp_gpu_buffer_destroy. */
emp_result_t emp_gpu_buffer_create(VkDeviceSize size, VkBufferUsageFlags usage, emp_gpu_buffer_t *buffer);
void emp_gpu_buffer_destroy(emp_gpu_buffer_t *buffer);

/* --- Images, in emp_gpu_image.c --- */

/* The image of a target or of a texture */
typedef struct emp_gpu_image {
    VkImage image;
    VkImageView view;
    emp_gpu_memory_t memory;
    uint32_t width;
    uint32_t height;
    VkFormat format;
    /* The last use in the recorded commands. The next barrier waits for it. */
    VkImageLayout layout;
    VkPipelineStageFlags2 stages;
    VkAccessFlags2 access;
} emp_gpu_image_t;

/* Returns the number of bytes of one pixel, or 0 if Empennage does not support the format. Each device with Vulkan 1.3
 * can filter the supported formats, draw into them and blend them. */
uint32_t emp_gpu_pixel_size(VkFormat format);

/* All bytes of image must be 0. After an error, the caller also calls emp_gpu_image_destroy. */
emp_result_t emp_gpu_image_create(uint32_t width, uint32_t height, VkFormat format, VkImageUsageFlags usage,
                                  emp_gpu_image_t *image);

/* The GPU must not use the image. */
void emp_gpu_image_destroy(emp_gpu_image_t *image);

/* Records a barrier between the last use of the image and this use. */
void emp_gpu_image_use(VkCommandBuffer commands, emp_gpu_image_t *image, VkImageLayout layout,
                       VkPipelineStageFlags2 stages, VkAccessFlags2 access);

/* Records the use as a texture of a fragment shader. Each texture with content has this use between two functions. */
void emp_gpu_image_end_use(VkCommandBuffer commands, emp_gpu_image_t *image);

/* Records that all pixels become transparent. The memory of a new image contains old data. */
void emp_gpu_image_clear(VkCommandBuffer commands, emp_gpu_image_t *image);

/* Waits for the GPU and copies the image to pixels, without padding between the rows. No frame is active. */
emp_result_t emp_gpu_image_read(emp_gpu_image_t *image, void *pixels, size_t size);

/* --- Windows, in emp_gpu_window.c --- */

/* The surface and the swapchain of a window */
typedef struct emp_gpu_window emp_gpu_window_t;

/* The first image makes the swapchain. Returns EMP_ERROR_NOT_SUPPORTED if the GPU cannot copy to the window. */
emp_result_t emp_gpu_window_create(emp_window_t *window, emp_gpu_window_t **created);

/* Waits for the GPU. window can be NULL. */
void emp_gpu_window_destroy(emp_gpu_window_t *window);

/* The image of the target changed in these areas. The window shows them later. */
void emp_gpu_window_add_areas(emp_gpu_window_t *window, const VkRect2D *changed, uint32_t changed_count);

/* Gets the next image of the window, and makes a new surface or swapchain if necessary. acquired is false if the window
 * shows no image now. After true, the caller calls emp_gpu_window_copy, submits the commands and calls
 * emp_gpu_window_present. If it cannot do this, it calls emp_gpu_window_lose_image. If the app has one window, this
 * function waits up to 100 ms for the image. With more windows it waits 2 ms or less, because the other windows would also
 * wait. */
emp_result_t emp_gpu_window_acquire(emp_gpu_window_t *window, bool *acquired);

/* Records the copy of all areas that the image does not have yet. Returns the semaphore for the submission. */
VkSemaphore emp_gpu_window_copy(emp_gpu_window_t *window, VkCommandBuffer commands, emp_gpu_image_t *source);

emp_result_t emp_gpu_window_present(emp_gpu_window_t *window);

/* The GPU did not get the commands. The next frame makes a new swapchain, thus the image is not lost forever. */
void emp_gpu_window_lose_image(emp_gpu_window_t *window);

/* See emp_gpu_target_is_behind. */
bool emp_gpu_window_is_behind(const emp_gpu_window_t *window);

/* --- Uploads, in emp_gpu_upload.c --- */

/* The functions of a start return an error, and the caller then calls the function of the stop. The stop needs the
 * device, and it waits for the GPU. */
emp_result_t emp_gpu_upload_start(void);
void emp_gpu_upload_stop(void);

/* Selects the command buffer of the active frame for the work outside a pass. NULL: no frame is active. */
void emp_gpu_upload_set_frame(VkCommandBuffer commands);

/* Tells this file if a pass of the frame is active. */
void emp_gpu_upload_set_pass(bool active);

/* Writes the command buffer for work outside a pass. In a pass, it returns EMP_ERROR_INVALID_ARGUMENT. */
emp_result_t emp_gpu_upload_commands(VkCommandBuffer *commands);

/* Gives the work that was recorded without a frame to the GPU. Call it before the submission of a frame. */
emp_result_t emp_gpu_upload_submit(void);

/* Releases the large staging buffers that no upload used for some time. Call it at the start of each frame. */
emp_result_t emp_gpu_upload_release_unused(void);

/* As emp_gpu_upload_submit, then waits for the GPU. No frame is active. */
emp_result_t emp_gpu_upload_finish(void);

/* Returns the number of the submission that contains the work until now. */
uint64_t emp_gpu_upload_submission(void);

/* Memory for one upload */
typedef struct emp_gpu_upload {
    VkCommandBuffer commands; /* The caller records its copy here. */
    VkBuffer buffer;
    VkDeviceSize offset;
    unsigned char *data; /* The caller writes the pixels here before it calls a different function. */
} emp_gpu_upload_t;

/* Reserves size bytes until the GPU completed the copy. */
emp_result_t emp_gpu_upload_begin(size_t size, emp_gpu_upload_t *upload);

/* --- Textures, in emp_gpu_texture.c --- */

struct emp_gpu_texture {
    emp_gpu_image_t image;
    VkDescriptorSet set;
    bool render_target;
    /* Only for a destroyed texture */
    uint64_t last_submission; /* the last one that can use the texture */
    emp_gpu_texture_t *next;
};

/* As emp_gpu_upload_start and emp_gpu_upload_stop */
emp_result_t emp_gpu_textures_start(void);
void emp_gpu_textures_stop(void);

/* Returns the layout of descriptor set 0, which each pipeline layout contains. */
const VkDescriptorSetLayout *emp_gpu_texture_set_layout(void);

/* Releases the destroyed textures that the GPU does not use now. It does not wait. */
emp_result_t emp_gpu_textures_release_unused(void);

/* Makes a texture without content transparent. The caller then replaces all pixels in the area replaced. If this is the
 * full texture, the function does nothing. */
void emp_gpu_texture_prepare(VkCommandBuffer commands, emp_gpu_texture_t *texture, VkRect2D replaced);

/* As emp_gpu_copy, from any image. The caller records the next use of the source. */
emp_result_t emp_gpu_texture_copy_image(VkCommandBuffer commands, emp_gpu_image_t *source, VkRect2D area,
                                        emp_gpu_texture_t *destination);

/* --- Pipelines, in emp_gpu_pipeline.c --- */

struct emp_gpu_pipeline {
    VkPipeline pipeline;
    VkPipelineLayout layout;
    uint32_t push_constant_size;
};

/* --- The file for the pipelines, in emp_gpu_pipeline_cache.c --- */

/* Copies the path. NULL: no file. No device runs. */
void emp_gpu_pipeline_cache_set_file(const char *path);

/* Reads the file and makes the cache. A failure is only a warning in the log. */
void emp_gpu_pipeline_cache_start(void);

/* Writes the file if the app made new pipelines, and destroys the cache. The device still exists. */
void emp_gpu_pipeline_cache_stop(void);

/* Returns VK_NULL_HANDLE if the app wants no file, or if the driver cannot make a cache. */
VkPipelineCache emp_gpu_pipeline_cache(void);

#endif
