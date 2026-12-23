/* Images that the GPU draws into or reads. */

#include "gpu_private.h"

#include <string.h>

static const VkImageSubresourceRange full_image = {
    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
    .levelCount = 1,
    .layerCount = 1,
};

uint32_t emp_gpu_pixel_size(VkFormat format)
{
    switch (format) {
    case VK_FORMAT_R8_UNORM:
        return 1;
    case VK_FORMAT_R8G8_UNORM:
        return 2;
    case VK_FORMAT_R8G8B8A8_UNORM:
    case VK_FORMAT_B8G8R8A8_UNORM:
        return 4;
    default:
        return 0;
    }
}

static emp_result_t bind_memory(emp_gpu_image_t *image)
{
    const VkDevice device = emp_gpu_device()->device;
    VkMemoryRequirements requirements;
    emp_vk.GetImageMemoryRequirements(device, image->image, &requirements);
    const emp_result_t result = emp_gpu_memory_take(&requirements, EMP_GPU_MEMORY_IMAGE, &image->memory);
    if (result != EMP_OK) {
        return result;
    }
    return emp_gpu_check(emp_vk.BindImageMemory(device, image->image, image->memory.memory, image->memory.offset),
                         "vkBindImageMemory");
}

emp_result_t emp_gpu_image_create(uint32_t width, uint32_t height, VkFormat format, VkImageUsageFlags usage,
                                  emp_gpu_image_t *image)
{
    const VkDevice device = emp_gpu_device()->device;
    const VkImageCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = format,
        .extent = {width, height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    image->width = width;
    image->height = height;
    image->format = format;
    image->layout = VK_IMAGE_LAYOUT_UNDEFINED;
    emp_result_t result = emp_gpu_check(emp_vk.CreateImage(device, &info, NULL, &image->image), "vkCreateImage");
    if (result == EMP_OK) {
        result = bind_memory(image);
    }
    if (result != EMP_OK) {
        return result;
    }
    const VkImageViewCreateInfo view = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = image->image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = format,
        .subresourceRange = full_image,
    };
    return emp_gpu_check(emp_vk.CreateImageView(device, &view, NULL, &image->view), "vkCreateImageView");
}

void emp_gpu_image_destroy(emp_gpu_image_t *image)
{
    if (image->view != VK_NULL_HANDLE) {
        emp_vk.DestroyImageView(emp_gpu_device()->device, image->view, NULL);
    }
    if (image->image != VK_NULL_HANDLE) {
        emp_vk.DestroyImage(emp_gpu_device()->device, image->image, NULL);
    }
    emp_gpu_memory_release(&image->memory);
    *image = (emp_gpu_image_t){0};
}

void emp_gpu_image_use(VkCommandBuffer commands, emp_gpu_image_t *image, VkImageLayout layout,
                       VkPipelineStageFlags2 stages, VkAccessFlags2 access)
{
    const VkImageMemoryBarrier2 barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = image->stages,
        .srcAccessMask = image->access,
        .dstStageMask = stages,
        .dstAccessMask = access,
        .oldLayout = image->layout,
        .newLayout = layout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = image->image,
        .subresourceRange = full_image,
    };
    const VkDependencyInfo info = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier,
    };
    emp_vk.CmdPipelineBarrier2(commands, &info);
    image->layout = layout;
    image->stages = stages;
    image->access = access;
}

void emp_gpu_image_end_use(VkCommandBuffer commands, emp_gpu_image_t *image)
{
    emp_gpu_image_use(commands, image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                      VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}

void emp_gpu_image_clear(VkCommandBuffer commands, emp_gpu_image_t *image)
{
    static const VkClearColorValue transparent = {0};
    emp_gpu_image_use(commands, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_CLEAR_BIT,
                      VK_ACCESS_2_TRANSFER_WRITE_BIT);
    emp_vk.CmdClearColorImage(commands, image->image, image->layout, &transparent, 1, &full_image);
}

/* Records the copy of the full image to the start of the buffer. The image then has its last use again. */
static void record_copy(VkCommandBuffer commands, emp_gpu_image_t *image, VkBuffer buffer)
{
    const emp_gpu_image_t last_use = *image;
    emp_gpu_image_use(commands, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT,
                      VK_ACCESS_2_TRANSFER_READ_BIT);
    const VkBufferImageCopy region = {
        .imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .imageExtent = {image->width, image->height, 1},
    };
    emp_vk.CmdCopyImageToBuffer(commands, image->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer, 1, &region);
    emp_gpu_image_use(commands, image, last_use.layout, last_use.stages, last_use.access);
    /* The CPU reads the buffer after the GPU completed the copy. */
    const VkMemoryBarrier2 barrier = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
        .srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT,
        .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT,
        .dstAccessMask = VK_ACCESS_2_HOST_READ_BIT,
    };
    const VkDependencyInfo info = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .memoryBarrierCount = 1,
        .pMemoryBarriers = &barrier,
    };
    emp_vk.CmdPipelineBarrier2(commands, &info);
}

emp_result_t emp_gpu_image_read(emp_gpu_image_t *image, void *pixels, size_t size)
{
    if (size != (size_t)image->width * image->height * emp_gpu_pixel_size(image->format)) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    emp_gpu_buffer_t buffer = {0};
    VkCommandBuffer commands = NULL;
    emp_result_t result = emp_gpu_upload_finish(); /* This returns an error if a frame is active. */
    if (result == EMP_OK) {
        result = emp_gpu_buffer_create(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &buffer);
    }
    if (result == EMP_OK) {
        result = emp_gpu_upload_commands(&commands);
    }
    if (result == EMP_OK) {
        record_copy(commands, image, buffer.buffer);
        result = emp_gpu_upload_finish();
    }
    if (result == EMP_OK) {
        result = emp_gpu_memory_invalidate(&buffer.memory);
    }
    if (result == EMP_OK) {
        (void)memcpy(pixels, buffer.memory.data, size);
    }
    emp_gpu_buffer_destroy(&buffer);
    return result;
}
