/* The image of a display and the frames that draw into it. */

#include "gpu_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>

enum {
    INSTANCES_SIZE = 1024 * 1024,   /* bytes of one buffer for instances */
    INSTANCE_BUFFERS_MAX = 8,       /* the buffers of one frame. Most frames need one. */
    INSTANCE_ALIGNMENT = 16         /* bytes. No component of an attribute is larger. */
};

/* The objects that the GPU uses until it completed the frame */
typedef struct frame_objects {
    emp_gpu_commands_t commands;
    emp_gpu_buffer_t instances[INSTANCE_BUFFERS_MAX]; /* A buffer stays here after the frame that needed it. */
    size_t instance_buffer;                           /* the index of the buffer with free space */
    size_t instances_used;                            /* bytes in this buffer */
} frame_objects_t;

struct emp_gpu_target {
    emp_gpu_window_t *window; /* NULL: the display has no window. */
    emp_gpu_image_t image;
    frame_objects_t frames[EMP_GPU_FRAMES_IN_FLIGHT];
    size_t current; /* the index of the frame that the caller records */
    uint32_t error_count; /* the number of errors at the start of the frame */
    bool in_frame;
    bool in_pass;
    emp_gpu_texture_t *pass_texture; /* the texture that the pass draws into, or NULL for the image */
    const emp_gpu_pipeline_t *pipeline; /* the selection of emp_gpu_bind */
};

/* --- Target --- */

static emp_result_t create_instances(emp_gpu_buffer_t *buffer)
{
    return emp_gpu_buffer_create(INSTANCES_SIZE, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, buffer);
}

emp_result_t emp_gpu_target_create(emp_window_t *window, emp_gpu_target_t **target)
{
    *target = NULL;
    if (emp_gpu_is_lost()) {
        return EMP_ERROR_GPU_LOST;
    }
    emp_gpu_target_t *made = emp_alloc_zeroed(1, sizeof(*made));
    if (made == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_result_t result = window != NULL ? emp_gpu_window_create(window, &made->window) : EMP_OK;
    for (size_t i = 0; i < EMP_GPU_FRAMES_IN_FLIGHT && result == EMP_OK; i++) {
        result = emp_gpu_commands_create(&made->frames[i].commands);
        if (result == EMP_OK) {
            result = create_instances(&made->frames[i].instances[0]);
        }
    }
    if (result != EMP_OK) {
        emp_gpu_target_destroy(made);
        return result;
    }
    *target = made;
    return EMP_OK;
}

void emp_gpu_target_destroy(emp_gpu_target_t *target)
{
    if (target == NULL) {
        return;
    }
    emp_gpu_window_destroy(target->window);
    for (size_t i = 0; i < EMP_GPU_FRAMES_IN_FLIGHT; i++) {
        emp_gpu_commands_destroy(&target->frames[i].commands); /* This waits for the frame. */
        for (size_t j = 0; j < INSTANCE_BUFFERS_MAX; j++) {
            emp_gpu_buffer_destroy(&target->frames[i].instances[j]);
        }
    }
    emp_gpu_image_destroy(&target->image);
    emp_free(target);
}

emp_result_t emp_gpu_target_read(emp_gpu_target_t *target, uint8_t *pixels, size_t size)
{
    emp_assert(!target->in_frame, "The frame ended before the program reads it.");
    if (target->image.image == VK_NULL_HANDLE) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return emp_gpu_image_read(&target->image, pixels, size);
}

/* --- Frame --- */

/* Makes the image again for a new size. */
static emp_result_t replace_image(emp_gpu_target_t *target, uint32_t width, uint32_t height)
{
    for (size_t i = 0; i < EMP_GPU_FRAMES_IN_FLIGHT; i++) {
        const emp_result_t result = emp_gpu_commands_wait(&target->frames[i].commands);
        if (result != EMP_OK) {
            return result;
        }
    }
    emp_gpu_image_destroy(&target->image);
    const VkImageUsageFlags usage =
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    const emp_result_t result = emp_gpu_image_create(width, height, EMP_GPU_TARGET_FORMAT, usage, &target->image);
    if (result != EMP_OK) {
        emp_gpu_image_destroy(&target->image);
    }
    return result;
}

emp_result_t emp_gpu_frame_begin(emp_gpu_target_t *target, uint32_t width, uint32_t height, emp_gpu_frame_t *frame)
{
    emp_assert(!target->in_frame, "The last frame ended.");
    *frame = (emp_gpu_frame_t){.target = target};
    if (emp_gpu_is_lost()) {
        return EMP_ERROR_GPU_LOST;
    }
    if (width == 0U || height == 0U || width > emp_gpu_device()->texture_size_max ||
        height > emp_gpu_device()->texture_size_max) {
        emp_log(EMP_LOG_ERROR, "The GPU cannot draw an image of %u x %u pixels.", (unsigned int)width,
                (unsigned int)height);
        return EMP_ERROR_LIMIT_REACHED;
    }
    const bool new_image = target->image.width != width || target->image.height != height;
    emp_result_t result = new_image ? replace_image(target, width, height) : EMP_OK;
    if (result != EMP_OK) {
        return result;
    }
    frame_objects_t *objects = &target->frames[target->current];
    result = emp_gpu_upload_submit(); /* The GPU does this work before the frame. */
    if (result == EMP_OK) {
        result = emp_gpu_textures_release_unused();
    }
    if (result == EMP_OK) {
        result = emp_gpu_commands_begin(&objects->commands);
    }
    if (result != EMP_OK) {
        return result;
    }
    objects->instance_buffer = 0;
    objects->instances_used = 0;
    emp_gpu_upload_set_frame(objects->commands.buffer);
    if (new_image) {
        emp_gpu_image_clear(objects->commands.buffer, &target->image);
    }
    target->in_frame = true;
    target->error_count = emp_gpu_error_count();
    frame->commands = objects->commands.buffer;
    frame->content_lost = new_image;
    return EMP_OK;
}

/* Gives the commands to the GPU. With an image of the window, the commands also copy to it, and the window shows it. */
static emp_result_t submit_frame(emp_gpu_target_t *target, bool has_window_image)
{
    emp_gpu_commands_t *commands = &target->frames[target->current].commands;
    target->current = (target->current + 1U) % EMP_GPU_FRAMES_IN_FLIGHT;
    if (!has_window_image) {
        return emp_gpu_commands_submit(commands, (emp_gpu_semaphores_t){0});
    }
    const emp_gpu_semaphores_t semaphores = emp_gpu_window_copy(target->window, commands->buffer, &target->image);
    const emp_result_t result = emp_gpu_commands_submit(commands, semaphores);
    if (result != EMP_OK) {
        emp_gpu_window_lose_image(target->window);
        return result;
    }
    return emp_gpu_window_present(target->window);
}

emp_result_t emp_gpu_frame_end(emp_gpu_frame_t *frame, const VkRect2D *changed, uint32_t changed_count)
{
    emp_gpu_target_t *target = frame->target;
    emp_assert(target->in_frame && !target->in_pass, "The frame started, and its last pass ended.");
    target->in_frame = false;
    emp_gpu_upload_set_frame(NULL);
    frame->incomplete = emp_gpu_error_count() != target->error_count;
    if (emp_gpu_is_lost()) {
        return EMP_ERROR_GPU_LOST;
    }
    bool has_window_image = false;
    emp_result_t window_result = EMP_OK;
    if (target->window != NULL) {
        emp_gpu_window_add_areas(target->window, changed, changed_count);
        window_result = emp_gpu_window_acquire(target->window, target->current, &has_window_image);
    }
    /* After an error of the window, the image of the target must still get the changes. */
    const emp_result_t result = submit_frame(target, has_window_image);
    return result == EMP_OK ? window_result : result;
}

bool emp_gpu_target_is_behind(const emp_gpu_target_t *target)
{
    return target->window != NULL && emp_gpu_window_is_behind(target->window);
}

emp_result_t emp_gpu_target_show(emp_gpu_target_t *target)
{
    emp_assert(!target->in_frame, "The frame ended.");
    if (emp_gpu_is_lost()) {
        return EMP_ERROR_GPU_LOST;
    }
    if (target->window == NULL || target->image.image == VK_NULL_HANDLE) {
        return EMP_OK;
    }
    emp_gpu_commands_t *commands = &target->frames[target->current].commands;
    bool has_window_image = false;
    emp_result_t result = emp_gpu_commands_wait(commands); /* The GPU then does not use the semaphore of this frame. */
    if (result == EMP_OK) {
        result = emp_gpu_window_acquire(target->window, target->current, &has_window_image);
    }
    if (result != EMP_OK || !has_window_image) {
        return result;
    }
    result = emp_gpu_upload_submit(); /* The numbers of the submissions must stay in the order of the calls. */
    if (result == EMP_OK) {
        result = emp_gpu_commands_begin(commands);
    }
    if (result != EMP_OK) {
        emp_gpu_window_lose_image(target->window);
        return result;
    }
    return submit_frame(target, true);
}

/* --- Pass --- */

emp_result_t emp_gpu_pass_begin(emp_gpu_frame_t *frame, emp_gpu_texture_t *texture, VkRect2D area, bool clear)
{
    emp_gpu_target_t *target = frame->target;
    emp_assert(target->in_frame && !target->in_pass, "The frame started, and its last pass ended.");
    if (texture != NULL) {
        if (!texture->render_target) {
            return EMP_ERROR_INVALID_ARGUMENT;
        }
        emp_gpu_texture_prepare(frame->commands, texture, clear ? area : (VkRect2D){0});
    }
    emp_gpu_image_t *image = texture != NULL ? &texture->image : &target->image;
    emp_gpu_image_use(frame->commands, image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                      VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                      VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    const VkRenderingAttachmentInfo attachment = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = image->view,
        .imageLayout = image->layout,
        .loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
    };
    const VkRenderingInfo info = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea = area,
        .layerCount = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments = &attachment,
    };
    const VkViewport viewport = {
        .width = (float)image->width,
        .height = (float)image->height,
        .maxDepth = 1.0f,
    };
    emp_vk.CmdBeginRendering(frame->commands, &info);
    emp_vk.CmdSetViewport(frame->commands, 0, 1, &viewport);
    emp_vk.CmdSetScissor(frame->commands, 0, 1, &area);
    emp_gpu_upload_set_pass(true);
    target->in_pass = true;
    target->pass_texture = texture;
    target->pipeline = NULL;
    return EMP_OK;
}

void emp_gpu_pass_end(emp_gpu_frame_t *frame)
{
    emp_gpu_target_t *target = frame->target;
    emp_assert(target->in_pass, "The pass started.");
    emp_vk.CmdEndRendering(frame->commands);
    if (target->pass_texture != NULL) {
        emp_gpu_image_end_use(frame->commands, &target->pass_texture->image);
        target->pass_texture = NULL;
    }
    emp_gpu_upload_set_pass(false);
    target->in_pass = false;
}

void emp_gpu_bind(emp_gpu_frame_t *frame, const emp_gpu_pipeline_t *pipeline, const emp_gpu_texture_t *texture)
{
    emp_assert(frame->target->in_pass, "The pass started.");
    emp_vk.CmdBindPipeline(frame->commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->pipeline);
    if (texture != NULL) {
        emp_assert(texture->image.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                   "The texture has content, and the pass does not draw into it.");
        emp_vk.CmdBindDescriptorSets(frame->commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->layout, 0, 1,
                                     &texture->set, 0, NULL);
    }
    frame->target->pipeline = pipeline;
}

void emp_gpu_push(emp_gpu_frame_t *frame, const void *data, size_t size)
{
    const emp_gpu_pipeline_t *pipeline = frame->target->pipeline;
    const bool is_valid = pipeline != NULL && size == pipeline->push_constant_size;
    emp_assert(is_valid, "The size is equal to push_constant_size of the pipeline.");
    if (is_valid) {
        emp_vk.CmdPushConstants(frame->commands, pipeline->layout,
                                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, (uint32_t)size, data);
    }
}

/* Selects the next buffer. The first frame that needs it makes it. */
static emp_result_t next_instances(frame_objects_t *objects)
{
    const size_t next = objects->instance_buffer + 1U;
    if (next == INSTANCE_BUFFERS_MAX) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    emp_gpu_buffer_t *buffer = &objects->instances[next];
    if (buffer->buffer == VK_NULL_HANDLE) {
        const emp_result_t result = create_instances(buffer);
        if (result != EMP_OK) {
            emp_gpu_buffer_destroy(buffer);
            return result;
        }
    }
    objects->instance_buffer = next;
    objects->instances_used = 0;
    return EMP_OK;
}

emp_result_t emp_gpu_instances(emp_gpu_frame_t *frame, size_t size, void **data)
{
    frame_objects_t *objects = &frame->target->frames[frame->target->current];
    *data = NULL;
    if (size > INSTANCES_SIZE) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    if (size > INSTANCES_SIZE - objects->instances_used) {
        const emp_result_t result = next_instances(objects);
        if (result != EMP_OK) {
            return result;
        }
    }
    const emp_gpu_buffer_t *buffer = &objects->instances[objects->instance_buffer];
    const VkDeviceSize offset = objects->instances_used;
    *data = (unsigned char *)buffer->memory.data + offset;
    emp_vk.CmdBindVertexBuffers(frame->commands, 0, 1, &buffer->buffer, &offset);
    const size_t end = objects->instances_used + size;
    objects->instances_used = (end + INSTANCE_ALIGNMENT - 1U) / INSTANCE_ALIGNMENT * INSTANCE_ALIGNMENT;
    return EMP_OK;
}

emp_result_t emp_gpu_copy(emp_gpu_frame_t *frame, const emp_gpu_texture_t *source, VkRect2D area,
                          emp_gpu_texture_t *destination)
{
    emp_gpu_target_t *target = frame->target;
    emp_assert(target->in_frame && !target->in_pass, "The frame started, and its last pass ended.");
    if (source == NULL) {
        return emp_gpu_texture_copy_image(frame->commands, &target->image, area, destination);
    }
    /* After the copy, the source is ready for a shader again, thus its state does not change. */
    emp_gpu_image_t image = source->image;
    const emp_result_t result = emp_gpu_texture_copy_image(frame->commands, &image, area, destination);
    if (result == EMP_OK) {
        emp_gpu_image_end_use(frame->commands, &image);
    }
    return result;
}
