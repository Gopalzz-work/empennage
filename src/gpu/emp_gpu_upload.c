/* The work for textures outside a pass, and the memory that the CPU fills for it.
 *
 * The work of an active frame goes into the command buffer of the frame. Without an active frame, it goes into a command
 * buffer of this file, which the GPU gets before the next frame. Thus the GPU does all work in the order of the calls. */

#include "gpu_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>

enum {
    COMMANDS_COUNT = 2,         /* The CPU records one command buffer while the GPU uses the other one. */
    STAGINGS_MAX = 64,          /* the staging buffers that the GPU can use at the same time */
    STAGING_SIZE = 1024 * 1024, /* bytes. A larger upload gets its own staging buffer. */
    STAGING_ALIGNMENT = 16,     /* bytes. A copy needs a multiple of 4 and of the size of a pixel. */
    KEEP_SUBMISSIONS = 60,      /* A large buffer stays free for so many submissions. A canvas can need it in each frame. */
    KEEP_SIZE_MAX = 128 * 1024 * 1024 /* bytes of all large buffers that are free */
};

/* A buffer that the CPU fills and the GPU copies to a texture. Many uploads share it. */
typedef struct staging {
    emp_gpu_buffer_t buffer; /* VK_NULL_HANDLE: this place is free. */
    size_t size;
    size_t used;
    uint64_t submission; /* the last one that uses the buffer */
} staging_t;

static emp_gpu_commands_t own_commands[COMMANDS_COUNT];
static size_t current; /* the index of the command buffer that this file records */
static bool is_recording;
static size_t waiting_bytes; /* the data for the commands in own_commands[current] */
static VkCommandBuffer frame_commands; /* NULL: no frame is active. */
static bool in_pass;
static staging_t stagings[STAGINGS_MAX];

static bool is_large(size_t size)
{
    return size > STAGING_SIZE;
}

static void destroy_staging(staging_t *staging)
{
    emp_gpu_buffer_destroy(&staging->buffer);
    *staging = (staging_t){0};
}

/* --- Commands --- */

emp_result_t emp_gpu_upload_start(void)
{
    emp_result_t result = EMP_OK;
    for (size_t i = 0; i < COMMANDS_COUNT && result == EMP_OK; i++) {
        result = emp_gpu_commands_create(&own_commands[i]);
    }
    return result;
}

void emp_gpu_upload_stop(void)
{
    for (size_t i = 0; i < COMMANDS_COUNT; i++) {
        emp_gpu_commands_destroy(&own_commands[i]);
    }
    for (size_t i = 0; i < STAGINGS_MAX; i++) {
        destroy_staging(&stagings[i]);
    }
    current = 0;
    is_recording = false;
    waiting_bytes = 0;
    frame_commands = NULL;
    in_pass = false;
}

void emp_gpu_upload_set_frame(VkCommandBuffer commands)
{
    emp_assert(commands == NULL || frame_commands == NULL, "Only one frame is active at a time.");
    frame_commands = commands;
    in_pass = false;
}

void emp_gpu_upload_set_pass(bool active)
{
    in_pass = active;
}

emp_result_t emp_gpu_upload_commands(VkCommandBuffer *commands)
{
    *commands = NULL;
    emp_assert(!in_pass, "The work for textures is outside a pass.");
    if (in_pass) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (frame_commands != NULL) {
        *commands = frame_commands;
        return EMP_OK;
    }
    if (!is_recording) {
        const emp_result_t result = emp_gpu_commands_begin(&own_commands[current]);
        if (result != EMP_OK) {
            return result;
        }
        is_recording = true;
    }
    *commands = own_commands[current].buffer;
    return EMP_OK;
}

emp_result_t emp_gpu_upload_submit(void)
{
    if (!is_recording) {
        return EMP_OK;
    }
    const emp_result_t result = emp_gpu_commands_submit(&own_commands[current], VK_NULL_HANDLE);
    current = (current + 1U) % COMMANDS_COUNT;
    is_recording = false;
    waiting_bytes = 0;
    return result;
}

emp_result_t emp_gpu_upload_finish(void)
{
    emp_assert(frame_commands == NULL, "No frame is active.");
    if (frame_commands != NULL) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    const emp_result_t result = emp_gpu_upload_submit();
    return result == EMP_OK ? emp_gpu_wait() : result;
}

uint64_t emp_gpu_upload_submission(void)
{
    const bool is_open = frame_commands != NULL || is_recording;
    return emp_gpu_last_submission() + (is_open ? 1U : 0U);
}

/* --- Staging buffers --- */

/* A buffer is empty again after the GPU completed its copies. */
emp_result_t emp_gpu_upload_release_unused(void)
{
    uint64_t completed = 0;
    const emp_result_t result = emp_gpu_completed_submission(&completed);
    if (result != EMP_OK) {
        return result;
    }
    size_t kept_size = 0;
    for (size_t i = 0; i < STAGINGS_MAX; i++) {
        staging_t *staging = &stagings[i];
        if (staging->buffer.buffer == VK_NULL_HANDLE || staging->submission > completed) {
            continue;
        }
        staging->used = 0;
        if (is_large(staging->size)) {
            kept_size += staging->size;
            if (kept_size > KEEP_SIZE_MAX || completed - staging->submission >= KEEP_SUBMISSIONS) {
                kept_size -= staging->size;
                destroy_staging(staging);
            }
        }
    }
    return EMP_OK;
}

/* Returns the smallest buffer with size free bytes, or NULL. A small upload does not use a large buffer, because the next
 * large upload then finds no free one. */
static staging_t *find_space(size_t size)
{
    staging_t *found = NULL;
    for (size_t i = 0; i < STAGINGS_MAX; i++) {
        staging_t *staging = &stagings[i];
        if (staging->buffer.buffer != VK_NULL_HANDLE && is_large(staging->size) == is_large(size) &&
            size <= staging->size - staging->used && (found == NULL || staging->size < found->size)) {
            found = staging;
        }
    }
    return found;
}

/* Returns a place without a buffer. If there is none, a large buffer that is free loses its place. Returns NULL if the GPU
 * uses all buffers. */
static staging_t *find_place(void)
{
    staging_t *found = NULL;
    for (size_t i = 0; i < STAGINGS_MAX; i++) {
        if (stagings[i].buffer.buffer == VK_NULL_HANDLE) {
            return &stagings[i];
        }
        found = is_large(stagings[i].size) && stagings[i].used == 0U ? &stagings[i] : found;
    }
    if (found != NULL) {
        destroy_staging(found);
    }
    return found;
}

/* Finds a buffer with size free bytes, or makes one. Writes NULL if all places are in use. */
static emp_result_t find_staging(size_t size, staging_t **staging)
{
    *staging = NULL;
    const emp_result_t released = emp_gpu_upload_release_unused();
    if (released != EMP_OK) {
        return released;
    }
    *staging = find_space(size);
    staging_t *free_place = *staging == NULL ? find_place() : NULL;
    if (free_place == NULL) {
        return EMP_OK;
    }
    free_place->size = is_large(size) ? size : STAGING_SIZE;
    const emp_result_t result =
        emp_gpu_buffer_create(free_place->size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &free_place->buffer);
    if (result != EMP_OK) {
        destroy_staging(free_place);
        return result;
    }
    *staging = free_place;
    return EMP_OK;
}

emp_result_t emp_gpu_upload_begin(size_t size, emp_gpu_upload_t *upload)
{
    *upload = (emp_gpu_upload_t){0};
    if (size > SIZE_MAX - STAGING_ALIGNMENT) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    const size_t reserved = (size + STAGING_ALIGNMENT - 1U) / STAGING_ALIGNMENT * STAGING_ALIGNMENT;
    emp_result_t result = EMP_OK;
    /* An app can load many images before its first frame. The GPU then starts early, and the buffers are free again. */
    if (waiting_bytes > 0U && (reserved > STAGING_SIZE || waiting_bytes > STAGING_SIZE - reserved)) {
        result = emp_gpu_upload_submit();
    }
    staging_t *staging = NULL;
    if (result == EMP_OK) {
        result = find_staging(reserved, &staging);
    }
    if (result == EMP_OK && staging == NULL && frame_commands == NULL) {
        result = emp_gpu_upload_finish();
        result = result == EMP_OK ? find_staging(reserved, &staging) : result;
    }
    if (result == EMP_OK && staging == NULL) {
        emp_log(EMP_LOG_ERROR, "A frame has too many large uploads. The limit is %d.", (int)STAGINGS_MAX);
        result = EMP_ERROR_LIMIT_REACHED;
    }
    if (result == EMP_OK) {
        result = emp_gpu_upload_commands(&upload->commands);
    }
    if (result != EMP_OK) {
        return result;
    }
    upload->buffer = staging->buffer.buffer;
    upload->offset = staging->used;
    upload->data = (unsigned char *)staging->buffer.memory.data + staging->used;
    staging->used += reserved;
    staging->submission = emp_gpu_upload_submission();
    waiting_bytes += frame_commands == NULL ? reserved : 0U;
    return EMP_OK;
}
