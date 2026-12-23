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
    PFN_vkCreateDevice CreateDevice;
    PFN_vkGetDeviceProcAddr GetDeviceProcAddr;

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
    PFN_vkCreateShaderModule CreateShaderModule;
    PFN_vkDestroyShaderModule DestroyShaderModule;
    PFN_vkCreatePipelineLayout CreatePipelineLayout;
    PFN_vkDestroyPipelineLayout DestroyPipelineLayout;
    PFN_vkCreateGraphicsPipelines CreateGraphicsPipelines;
    PFN_vkDestroyPipeline DestroyPipeline;
    PFN_vkCmdPipelineBarrier2 CmdPipelineBarrier2;
    PFN_vkCmdClearColorImage CmdClearColorImage;
    PFN_vkCmdCopyImageToBuffer CmdCopyImageToBuffer;
    PFN_vkCmdBeginRendering CmdBeginRendering;
    PFN_vkCmdEndRendering CmdEndRendering;
    PFN_vkCmdSetViewport CmdSetViewport;
    PFN_vkCmdSetScissor CmdSetScissor;
    PFN_vkCmdBindPipeline CmdBindPipeline;
    PFN_vkCmdBindVertexBuffers CmdBindVertexBuffers;
    PFN_vkCmdPushConstants CmdPushConstants;
} emp_gpu_functions_t;

extern emp_gpu_functions_t emp_vk;

/* These functions fill emp_vk. A missing function gives EMP_ERROR_NO_VULKAN and a message in the log. */
emp_result_t emp_gpu_load_library(void);
emp_result_t emp_gpu_load_instance(VkInstance instance, bool validation);
emp_result_t emp_gpu_load_device(VkDevice device);

/* Changes a Vulkan result to a result of Empennage. An error goes to the log with the name of the Vulkan function. */
emp_result_t emp_gpu_check(VkResult result, const char *function);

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

/* Ends the recording and gives the commands to the GPU. */
emp_result_t emp_gpu_commands_submit(emp_gpu_commands_t *commands);

/* Waits until the GPU completed the last submission of these commands. */
emp_result_t emp_gpu_commands_wait(const emp_gpu_commands_t *commands);

/* Waits for all submissions. */
emp_result_t emp_gpu_wait(void);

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

/* The CPU writes the buffer. If usage is only VK_BUFFER_USAGE_TRANSFER_DST_BIT, the CPU reads the buffer.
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
    /* The last use in the recorded commands. The next barrier waits for it. */
    VkImageLayout layout;
    VkPipelineStageFlags2 stages;
    VkAccessFlags2 access;
} emp_gpu_image_t;

/* All bytes of image must be 0. After an error, the caller also calls emp_gpu_image_destroy. */
emp_result_t emp_gpu_image_create(uint32_t width, uint32_t height, VkFormat format, VkImageUsageFlags usage,
                                  emp_gpu_image_t *image);

/* The GPU must not use the image. */
void emp_gpu_image_destroy(emp_gpu_image_t *image);

/* Records a barrier between the last use of the image and this use. */
void emp_gpu_image_use(VkCommandBuffer commands, emp_gpu_image_t *image, VkImageLayout layout,
                       VkPipelineStageFlags2 stages, VkAccessFlags2 access);

/* Waits for the GPU and copies the image to pixels, with 4 bytes for each pixel. */
emp_result_t emp_gpu_image_read(emp_gpu_image_t *image, void *pixels, size_t size);

/* --- Pipelines, in emp_gpu_pipeline.c --- */

struct emp_gpu_pipeline {
    VkPipeline pipeline;
    VkPipelineLayout layout;
    uint32_t push_constant_size;
};

#endif
