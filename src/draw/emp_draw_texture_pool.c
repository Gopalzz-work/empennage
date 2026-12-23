/* The textures that the renderer draws into. Layers and effects use them one after the other.
 *
 * A texture can go to its next user in the same frame, because the GPU does the work in the order of the calls. */

#include "draw_private.h"

#include <emp_internal/log.h>
#include <empennage/limits.h>

enum {
    TEXTURES_MAX = 64,
    SIZE_STEP = 64,   /* pixels. The sizes are multiples of this value, thus a texture fits to more layers. */
    KEEP_FRAMES = 600, /* A texture without a user stays for this number of frames. */
    /* After a new size, for example in a larger window, this number is sufficient. Each window draws one of the frames in
     * turn, thus it finds its textures again two times. */
    NEW_SIZE_FRAMES = 2 * EMP_WINDOWS_MAX
};

static emp_draw_pool_texture_t textures[TEXTURES_MAX];
static uint32_t frame_number;

static bool is_free(const emp_draw_pool_texture_t *texture)
{
    return texture->texture != NULL && texture->user == NULL;
}

/* Destroys the textures without a user that the last frames did not use. */
static void release_old(uint32_t frame_count)
{
    for (size_t i = 0; i < TEXTURES_MAX; i++) {
        if (is_free(&textures[i]) && frame_number - textures[i].last_frame >= frame_count) {
            emp_gpu_texture_destroy(textures[i].texture);
            textures[i] = (emp_draw_pool_texture_t){0};
        }
    }
}

static uint32_t round_size(uint32_t size)
{
    const uint32_t rounded = (size + SIZE_STEP - 1U) / SIZE_STEP * SIZE_STEP;
    const uint32_t size_max = emp_gpu_device()->texture_size_max;
    return size <= size_max && rounded > size_max ? size_max : rounded;
}

static emp_draw_pool_texture_t *create_texture(uint32_t width, uint32_t height)
{
    release_old(NEW_SIZE_FRAMES);
    for (size_t i = 0; i < TEXTURES_MAX; i++) {
        emp_draw_pool_texture_t *texture = &textures[i];
        if (texture->texture == NULL) {
            const emp_gpu_texture_desc_t desc = {
                .width = round_size(width),
                .height = round_size(height),
                .format = EMP_GPU_TARGET_FORMAT,
                .render_target = true,
            };
            if (emp_gpu_texture_create(&desc, &texture->texture) != EMP_OK) {
                return NULL;
            }
            texture->width = desc.width;
            texture->height = desc.height;
            return texture;
        }
    }
    emp_log(EMP_LOG_ERROR, "A frame has too many layers at the same time. The limit is %d.", (int)TEXTURES_MAX);
    return NULL;
}

const emp_draw_pool_texture_t *emp_draw_find_texture(const void *user)
{
    for (size_t i = 0; i < TEXTURES_MAX; i++) {
        if (textures[i].user == user) {
            return &textures[i];
        }
    }
    return NULL;
}

const emp_draw_pool_texture_t *emp_draw_take_texture(const void *user, uint32_t width, uint32_t height)
{
    emp_draw_pool_texture_t *best = NULL;
    for (size_t i = 0; i < TEXTURES_MAX; i++) {
        emp_draw_pool_texture_t *texture = &textures[i];
        if (is_free(texture) && texture->width >= width && texture->height >= height &&
            (best == NULL ||
             (uint64_t)texture->width * texture->height < (uint64_t)best->width * best->height)) {
            best = texture;
        }
    }
    if (best == NULL) {
        best = create_texture(width, height);
    }
    if (best != NULL) {
        best->user = user;
        best->last_frame = frame_number;
    }
    return best;
}

void emp_draw_return_texture(const void *user)
{
    for (size_t i = 0; i < TEXTURES_MAX; i++) {
        if (textures[i].user == user) {
            textures[i].user = NULL;
        }
    }
}

void emp_draw_texture_pool_end(void)
{
    release_old(KEEP_FRAMES);
    frame_number++;
}

void emp_draw_texture_pool_stop(void)
{
    for (size_t i = 0; i < TEXTURES_MAX; i++) {
        emp_gpu_texture_destroy(textures[i].texture);
        textures[i] = (emp_draw_pool_texture_t){0};
    }
    frame_number = 0;
}
