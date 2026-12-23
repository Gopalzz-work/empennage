/* Textures. Between two uses, each texture with content is ready for a fragment shader. */

#include "gpu_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <string.h>

enum { TEXTURES_MAX = 1024 };

/* All descriptor sets have this layout: one texture with the sampler. */
static VkSampler sampler;
static VkDescriptorSetLayout set_layout;
static VkDescriptorPool pool;

static size_t texture_count; /* also the textures in the list */

/* The destroyed textures that the GPU can still use, the oldest one first */
static emp_gpu_texture_t *first_destroyed;
static emp_gpu_texture_t *last_destroyed;

/* --- Start and stop --- */

static emp_result_t create_sampler(void)
{
    const VkSamplerCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_LINEAR,
        .minFilter = VK_FILTER_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    };
    return emp_gpu_check(emp_vk.CreateSampler(emp_gpu_device()->device, &info, NULL, &sampler), "vkCreateSampler");
}

static emp_result_t create_set_layout(void)
{
    const VkDescriptorSetLayoutBinding binding = {
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        .pImmutableSamplers = &sampler,
    };
    const VkDescriptorSetLayoutCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings = &binding,
    };
    return emp_gpu_check(emp_vk.CreateDescriptorSetLayout(emp_gpu_device()->device, &info, NULL, &set_layout),
                         "vkCreateDescriptorSetLayout");
}

static emp_result_t create_pool(void)
{
    const VkDescriptorPoolSize size = {
        .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = TEXTURES_MAX,
    };
    const VkDescriptorPoolCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
        .maxSets = TEXTURES_MAX,
        .poolSizeCount = 1,
        .pPoolSizes = &size,
    };
    return emp_gpu_check(emp_vk.CreateDescriptorPool(emp_gpu_device()->device, &info, NULL, &pool),
                         "vkCreateDescriptorPool");
}

emp_result_t emp_gpu_textures_start(void)
{
    emp_result_t result = create_sampler();
    if (result == EMP_OK) {
        result = create_set_layout();
    }
    if (result == EMP_OK) {
        result = create_pool();
    }
    return result;
}

/* The GPU must not use the texture. */
static void release(emp_gpu_texture_t *texture)
{
    if (texture->set != VK_NULL_HANDLE) {
        /* This function has no error. */
        (void)emp_vk.FreeDescriptorSets(emp_gpu_device()->device, pool, 1, &texture->set);
    }
    emp_gpu_image_destroy(&texture->image);
    emp_free(texture);
    texture_count--;
}

/* Releases the destroyed textures that no submission after this one uses. */
static void release_until(uint64_t submission)
{
    for (size_t i = 0; i < TEXTURES_MAX && first_destroyed != NULL && first_destroyed->last_submission <= submission;
         i++) {
        emp_gpu_texture_t *texture = first_destroyed;
        first_destroyed = texture->next;
        release(texture);
    }
    if (first_destroyed == NULL) {
        last_destroyed = NULL;
    }
}

void emp_gpu_textures_stop(void)
{
    const VkDevice device = emp_gpu_device()->device;
    if (first_destroyed != NULL) {
        (void)emp_gpu_wait(); /* After an error, the GPU does not use the textures. */
        release_until(UINT64_MAX);
    }
    if (pool != VK_NULL_HANDLE) {
        emp_vk.DestroyDescriptorPool(device, pool, NULL);
    }
    if (set_layout != VK_NULL_HANDLE) {
        emp_vk.DestroyDescriptorSetLayout(device, set_layout, NULL);
    }
    if (sampler != VK_NULL_HANDLE) {
        emp_vk.DestroySampler(device, sampler, NULL);
    }
    pool = VK_NULL_HANDLE;
    set_layout = VK_NULL_HANDLE;
    sampler = VK_NULL_HANDLE;
    texture_count = 0;
}

const VkDescriptorSetLayout *emp_gpu_texture_set_layout(void)
{
    return &set_layout;
}

emp_result_t emp_gpu_textures_release_unused(void)
{
    if (first_destroyed == NULL) {
        return EMP_OK;
    }
    uint64_t completed = 0;
    const emp_result_t result = emp_gpu_completed_submission(&completed);
    if (result == EMP_OK) {
        release_until(completed);
    }
    return result;
}

/* --- Create and destroy --- */

static emp_result_t create_set(emp_gpu_texture_t *texture)
{
    const VkDevice device = emp_gpu_device()->device;
    const VkDescriptorSetAllocateInfo info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &set_layout,
    };
    const emp_result_t result =
        emp_gpu_check(emp_vk.AllocateDescriptorSets(device, &info, &texture->set), "vkAllocateDescriptorSets");
    if (result != EMP_OK) {
        texture->set = VK_NULL_HANDLE;
        return result;
    }
    const VkDescriptorImageInfo image = {
        .imageView = texture->image.view,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const VkWriteDescriptorSet write = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = texture->set,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo = &image,
    };
    emp_vk.UpdateDescriptorSets(device, 1, &write, 0, NULL);
    return EMP_OK;
}

static emp_result_t check_desc(const emp_gpu_texture_desc_t *desc)
{
    if (desc->width == 0U || desc->height == 0U) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (emp_gpu_pixel_size(desc->format) == 0U) {
        return EMP_ERROR_NOT_SUPPORTED;
    }
    const uint32_t size_max = emp_gpu_device()->texture_size_max;
    if (desc->width > size_max || desc->height > size_max) {
        emp_log(EMP_LOG_ERROR, "The GPU cannot make a texture of %u x %u pixels. The limit is %u.",
                (unsigned int)desc->width, (unsigned int)desc->height, (unsigned int)size_max);
        return EMP_ERROR_LIMIT_REACHED;
    }
    const emp_result_t result = emp_gpu_textures_release_unused();
    if (result == EMP_OK && texture_count == TEXTURES_MAX) {
        emp_log(EMP_LOG_ERROR, "There are too many textures. The limit is %d.", (int)TEXTURES_MAX);
        return EMP_ERROR_LIMIT_REACHED;
    }
    return result;
}

emp_result_t emp_gpu_texture_create(const emp_gpu_texture_desc_t *desc, emp_gpu_texture_t **texture)
{
    *texture = NULL;
    emp_result_t result = check_desc(desc);
    if (result != EMP_OK) {
        return result;
    }
    emp_gpu_texture_t *made = emp_alloc_zeroed(1, sizeof(*made));
    if (made == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    texture_count++;
    made->render_target = desc->render_target;
    const VkImageUsageFlags usage =
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
        (desc->render_target ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : 0U);
    result = emp_gpu_image_create(desc->width, desc->height, desc->format, usage, &made->image);
    if (result == EMP_OK) {
        result = create_set(made);
    }
    if (result != EMP_OK) {
        release(made);
        return result;
    }
    *texture = made;
    return EMP_OK;
}

void emp_gpu_texture_destroy(emp_gpu_texture_t *texture)
{
    if (texture == NULL) {
        return;
    }
    texture->last_submission = emp_gpu_upload_submission();
    texture->next = NULL;
    if (last_destroyed != NULL) {
        last_destroyed->next = texture;
    } else {
        first_destroyed = texture;
    }
    last_destroyed = texture;
    (void)emp_gpu_textures_release_unused(); /* After an error, the stop releases the texture. */
}

/* --- Use --- */

static bool is_inside(VkRect2D area, uint32_t width, uint32_t height)
{
    return area.offset.x >= 0 && area.offset.y >= 0 && area.extent.width > 0U && area.extent.height > 0U &&
           (uint32_t)area.offset.x < width && (uint32_t)area.offset.y < height &&
           area.extent.width <= width - (uint32_t)area.offset.x &&
           area.extent.height <= height - (uint32_t)area.offset.y;
}

void emp_gpu_texture_prepare(VkCommandBuffer commands, emp_gpu_texture_t *texture, VkRect2D replaced)
{
    const bool is_full = replaced.extent.width == texture->image.width &&
                         replaced.extent.height == texture->image.height;
    if (texture->image.layout == VK_IMAGE_LAYOUT_UNDEFINED && !is_full) {
        emp_gpu_image_clear(commands, &texture->image);
    }
}

emp_result_t emp_gpu_texture_write(emp_gpu_texture_t *texture, VkRect2D area, const void *pixels, size_t stride)
{
    emp_gpu_image_t *image = &texture->image;
    const uint32_t pixel_size = emp_gpu_pixel_size(image->format);
    if (!is_inside(area, image->width, image->height) || stride / pixel_size < area.extent.width) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    const size_t row_size = (size_t)area.extent.width * pixel_size;
    if (row_size > SIZE_MAX / area.extent.height) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    emp_gpu_upload_t upload;
    const emp_result_t result = emp_gpu_upload_begin(row_size * area.extent.height, &upload);
    if (result != EMP_OK) {
        return result;
    }
    for (size_t row = 0; row < area.extent.height; row++) {
        (void)memcpy(upload.data + row * row_size, (const unsigned char *)pixels + row * stride, row_size);
    }
    emp_gpu_texture_prepare(upload.commands, texture, area);
    emp_gpu_image_use(upload.commands, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT,
                      VK_ACCESS_2_TRANSFER_WRITE_BIT);
    const VkBufferImageCopy region = {
        .bufferOffset = upload.offset,
        .imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .imageOffset = {area.offset.x, area.offset.y, 0},
        .imageExtent = {area.extent.width, area.extent.height, 1},
    };
    emp_vk.CmdCopyBufferToImage(upload.commands, upload.buffer, image->image, image->layout, 1, &region);
    emp_gpu_image_end_use(upload.commands, image);
    return EMP_OK;
}

emp_result_t emp_gpu_texture_read(emp_gpu_texture_t *texture, void *pixels, size_t size)
{
    if (texture->image.layout == VK_IMAGE_LAYOUT_UNDEFINED) {
        return EMP_ERROR_INVALID_ARGUMENT; /* The texture has no content. */
    }
    return emp_gpu_image_read(&texture->image, pixels, size);
}

emp_result_t emp_gpu_texture_copy_image(VkCommandBuffer commands, emp_gpu_image_t *source, VkRect2D area,
                                        emp_gpu_texture_t *destination)
{
    emp_gpu_image_t *image = &destination->image;
    if (source->image == image->image || source->layout == VK_IMAGE_LAYOUT_UNDEFINED ||
        !is_inside(area, source->width, source->height) || area.extent.width > image->width ||
        area.extent.height > image->height ||
        emp_gpu_pixel_size(source->format) != emp_gpu_pixel_size(image->format)) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    emp_gpu_texture_prepare(commands, destination, (VkRect2D){.extent = area.extent});
    emp_gpu_image_use(commands, source, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT,
                      VK_ACCESS_2_TRANSFER_READ_BIT);
    emp_gpu_image_use(commands, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT,
                      VK_ACCESS_2_TRANSFER_WRITE_BIT);
    const VkImageCopy region = {
        .srcSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .srcOffset = {area.offset.x, area.offset.y, 0},
        .dstSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .extent = {area.extent.width, area.extent.height, 1},
    };
    emp_vk.CmdCopyImage(commands, source->image, source->layout, image->image, image->layout, 1, &region);
    emp_gpu_image_end_use(commands, image);
    return EMP_OK;
}
