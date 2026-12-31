/* The Vulkan device, GPU memory, pipelines and frames. The draw module is the only caller. */

#ifndef EMP_INTERNAL_GPU_H
#define EMP_INTERNAL_GPU_H

/* Empennage loads all Vulkan functions while the program runs. */
#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif

#include <empennage/core.h>
#include <empennage/renderer.h>
#include <empennage/window.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <vulkan/vulkan_core.h>

/* Driver reset: if a function returns EMP_ERROR_GPU_LOST, the content of all objects of this module is lost. The caller
 * destroys its textures, pipelines and targets, calls emp_gpu_restart, and makes them again. The result of a failed
 * submission is also EMP_ERROR_GPU_LOST, because the GPU did not get the new content of the textures. */

/* --- Device --- */

/* Starts Vulkan 1.3 and selects a device. It needs no window. With config->vulkan_validation, a validation message goes
 * to the log as an error that starts with EMP_VALIDATION_PREFIX of render_driver.h. If the validation layer is not
 * installed, this is also such a message. An app then continues, and a test fails.
 * Returns EMP_ERROR_NO_VULKAN if no device is usable. The log contains the reason. */
emp_result_t emp_gpu_start(const emp_config_t *config);

/* Destroys the device. The caller destroys its own objects first. */
void emp_gpu_stop(void);

/* Makes a new device after a driver reset, with the configuration of emp_gpu_start. The GPU can be a different one. After an
 * error, no device runs, and the caller can call the function again. After a reset, the Vulkan instance can know a GPU that
 * does not exist now (Vulkan specification, "Lost Device"). new_instance also replaces the instance. The caller sets it if
 * a restart without it did not help. */
emp_result_t emp_gpu_restart(bool new_instance);

/* Asks the driver if the device still works, without a submission and without a wait. An idle app draws no frame, thus it does
 * not see a driver reset. */
emp_result_t emp_gpu_check_device(void);

typedef struct emp_gpu_device {
    VkInstance instance;
    VkPhysicalDevice physical_device;
    VkDevice device;
    VkQueue queue;
    uint32_t queue_family;
    uint32_t texture_size_max; /* the largest width and height of a texture */
    bool dual_source_blending;
} emp_gpu_device_t;

/* Returns NULL if the device does not run. */
const emp_gpu_device_t *emp_gpu_device(void);

/* Returns a Vulkan function of the device, for example "vkCmdDraw". Returns NULL if the device does not have it. */
PFN_vkVoidFunction emp_gpu_function(const char *name);

/* Writes the device name, the driver name and the features. */
void emp_gpu_get_info(emp_renderer_info_t *info);

/* --- Textures --- */

/* A fragment shader reads its texture as "layout(set = 0, binding = 0) uniform sampler2D". The filter is linear, and a
 * position outside the texture gives the nearest pixel of the edge. To read a pixel without the filter, a shader uses
 * texelFetch.
 *
 * The functions for textures work outside a frame and between two passes of a frame, but not in a pass. The GPU does
 * the work in the order of the calls. For example, a frame can draw with a texture, write to it, and draw with it again
 * in the next pass: the first pass shows the old content, and the second pass shows the new content. */
typedef struct emp_gpu_texture emp_gpu_texture_t;

typedef struct emp_gpu_texture_desc {
    uint32_t width;
    uint32_t height;
    VkFormat format; /* R8, R8G8, R8G8B8A8 or B8G8R8A8, each with UNORM. Others return EMP_ERROR_NOT_SUPPORTED. */
    bool render_target; /* emp_gpu_pass_begin can draw into the texture. */
} emp_gpu_texture_desc_t;

/* The memory comes from large blocks. Returns EMP_ERROR_LIMIT_REACHED if the blocks are full, if there are too many
 * textures, or if the size is above texture_size_max. A new texture has no content: emp_gpu_bind accepts it after the
 * first write, pass or copy. The pixels that this first use does not change are transparent. */
emp_result_t emp_gpu_texture_create(const emp_gpu_texture_desc_t *desc, emp_gpu_texture_t **texture);

/* The caller must not use the texture after this call. The texture, its memory and its descriptor stay until the GPU
 * completed the last frame that uses them, also if this frame is active now. texture can be NULL. */
void emp_gpu_texture_destroy(emp_gpu_texture_t *texture);

/* Copies pixels to an area of the texture. The function copies the pixels before it returns. Later passes see the new
 * content, and earlier passes of the active frame see the old content. Call it outside a frame or between two passes,
 * but not in a pass. stride is the number of bytes from one row to the next. */
emp_result_t emp_gpu_texture_write(emp_gpu_texture_t *texture, VkRect2D area, const void *pixels, size_t stride);

/* Waits for the GPU and copies the full texture to pixels, without padding between the rows. Do not call it during a
 * frame. */
emp_result_t emp_gpu_texture_read(emp_gpu_texture_t *texture, void *pixels, size_t size);

/* Returns the number of calls of vkAllocateMemory since emp_gpu_start. A test compares two values to check a steady
 * frame. */
uint32_t emp_gpu_allocation_count(void);

/* Returns the bytes of all memory blocks that Empennage has from Vulkan now. The memory of the driver is not included. */
uint64_t emp_gpu_reserved_memory(void);

/* --- Pipelines --- */

typedef struct emp_gpu_shader {
    const uint32_t *code; /* SPIR-V, from the generated C data */
    size_t size;          /* bytes */
} emp_gpu_shader_t;

typedef enum emp_gpu_blend {
    EMP_GPU_BLEND_NONE,
    EMP_GPU_BLEND_ALPHA,      /* The color of the shader is already multiplied by its alpha. */
    EMP_GPU_BLEND_DUAL_SOURCE, /* The shader supplies one alpha for each color. It needs dual_source_blending. */
    /* The shader supplies only an alpha. It multiplies the color and the alpha of the target. This is correct only if the
     * colors of the target are multiplied by their alpha. */
    EMP_GPU_BLEND_MASK
} emp_gpu_blend_t;

enum { EMP_GPU_PUSH_CONSTANTS_MAX = 128 }; /* bytes. Vulkan does not guarantee more. */

/* All pipelines draw instances of one rectangle without vertex data: the shader calculates the corners. The corners are
 * a triangle strip, thus a draw command has 4 vertices. */
typedef struct emp_gpu_pipeline_desc {
    emp_gpu_shader_t vertex;
    emp_gpu_shader_t fragment;
    uint32_t instance_size; /* bytes of one instance */
    const VkVertexInputAttributeDescription *attributes;
    uint32_t attribute_count;
    uint32_t push_constant_size; /* bytes, for the vertex and the fragment shader. See EMP_GPU_PUSH_CONSTANTS_MAX. */
    emp_gpu_blend_t blend;
    VkFormat target_format;
} emp_gpu_pipeline_desc_t;

typedef struct emp_gpu_pipeline emp_gpu_pipeline_t;

/* Makes a pipeline. A call in a frame is permitted, also in a pass. The driver compiles the shaders, and the function waits
 * for it. After an error in a frame, emp_gpu_frame_end sets incomplete. */
emp_result_t emp_gpu_pipeline_create(const emp_gpu_pipeline_desc_t *desc, emp_gpu_pipeline_t **pipeline);

/* Destroys the pipeline after the last frame that uses it. pipeline can be NULL. */
void emp_gpu_pipeline_destroy(emp_gpu_pipeline_t *pipeline);

/* --- Targets and frames --- */

/* The format of the image of each target. The image contains sRGB values, but the format does not say this. Thus Vulkan
 * blends the stored values without a conversion. The LVGL software renderer does the same, and the two renderers must
 * agree. */
#define EMP_GPU_TARGET_FORMAT VK_FORMAT_R8G8B8A8_UNORM

/* The image of one display. It keeps its content from frame to frame, thus a frame draws only the changed areas. If the
 * display has a window, the target also has the swapchain. */
typedef struct emp_gpu_target emp_gpu_target_t;

/* Makes the target of one display. window is NULL for a windowless display. Returns EMP_ERROR_NOT_SUPPORTED if the GPU cannot
 * copy images to the window. The log contains the reason. */
emp_result_t emp_gpu_target_create(emp_window_t *window, emp_gpu_target_t **target);

/* Waits for the frames of this target. If the target has a window, the function waits for all work of the GPU, also that of the
 * other targets. target can be NULL. */
void emp_gpu_target_destroy(emp_gpu_target_t *target);

typedef struct emp_gpu_frame {
    VkCommandBuffer commands; /* The caller records its draw commands here, inside a pass. */
    emp_gpu_target_t *target;
    bool content_lost; /* The size changed or the image is new. The caller must draw the full frame. */
    bool incomplete;   /* emp_gpu_frame_end writes it. A Vulkan function failed in the frame, thus items can be missing. */
} emp_gpu_frame_t;

/* Starts a frame with this size in pixels. Only one frame is active at a time, also if there are more targets. This is a
 * rule only for the caller, which records one frame after the other. It does not wait for the GPU: a frame of a
 * different target can still run on the GPU, or wait for its window. */
emp_result_t emp_gpu_frame_begin(emp_gpu_target_t *target, uint32_t width, uint32_t height, emp_gpu_frame_t *frame);

/* Starts to draw into the texture, or into the image of the target if texture is NULL. The commands change only the
 * pixels in area. If clear is true, the area is transparent first. The texture must have render_target. */
emp_result_t emp_gpu_pass_begin(emp_gpu_frame_t *frame, emp_gpu_texture_t *texture, VkRect2D area, bool clear);

/* Selects the pipeline and the texture that its fragment shader reads. texture is NULL if the shader reads none. A pass
 * cannot read the texture that it draws into. */
void emp_gpu_bind(emp_gpu_frame_t *frame, const emp_gpu_pipeline_t *pipeline, const emp_gpu_texture_t *texture);

/* Writes the push constants of the pipeline that emp_gpu_bind selected. size must be equal to push_constant_size of its
 * description. */
void emp_gpu_push(emp_gpu_frame_t *frame, const void *data, size_t size);

/* Reserves memory for the instances of this frame and selects it as the instance data. The caller writes size bytes to
 * data before the next emp_gpu function. The memory is valid for one frame.
 * A target starts with 1 MB for each frame. If a frame needs more, the target takes 1 MB more and keeps it, thus only the
 * first large frame allocates. Returns EMP_ERROR_LIMIT_REACHED if one call needs more than 1 MB or one frame needs more
 * than 8 MB. The caller must then write an error to the log. */
emp_result_t emp_gpu_instances(emp_gpu_frame_t *frame, size_t size, void **data);

/* Ends the pass. */
void emp_gpu_pass_end(emp_gpu_frame_t *frame);

/* Copies an area to the top left corner of a texture. source is a different texture, or NULL for the image of the
 * target. The pixels of the two must have the same number of bytes, and the copy does not change their order. Call it
 * outside a pass. A backdrop blur uses it to read the UI behind a widget. */
emp_result_t emp_gpu_copy(emp_gpu_frame_t *frame, const emp_gpu_texture_t *source, VkRect2D area,
                          emp_gpu_texture_t *destination);

/* Submits the frame. If the target has a window, it also shows the changed areas. A minimized or hidden window shows
 * nothing, does not wait, and returns EMP_OK. The first frame after the user makes it visible shows all changes. After an
 * error, the frame is not visible. */
emp_result_t emp_gpu_frame_end(emp_gpu_frame_t *frame, const VkRect2D *changed, uint32_t changed_count);

/* Returns true if the window shows an older image after the last frame, because the system gave no image for it in time or
 * the size of the window changed. The caller then calls emp_gpu_target_show from time to time. */
bool emp_gpu_target_is_behind(const emp_gpu_target_t *target);

/* Tries to show the image of the target in its window again. It draws no widgets. If the system still gives no image, it
 * does not wait and submits nothing, and the window stays behind. Do not call it during a frame. */
emp_result_t emp_gpu_target_show(emp_gpu_target_t *target);

/* Waits for the last frame and copies the image, with 4 bytes red, green, blue and alpha for each pixel. Do not call it
 * during a frame. */
emp_result_t emp_gpu_target_read(emp_gpu_target_t *target, uint8_t *pixels, size_t size);

/* For tests: all next frames return EMP_ERROR_GPU_LOST until emp_gpu_restart. */
void emp_gpu_simulate_reset(void);

/* For tests: the next emp_gpu_start acts as if the GPU had no dual-source blending. The later ones are normal again. The
 * device starts without the feature, thus the validation layers find a use of it. */
void emp_gpu_simulate_no_dual_source(void);

#endif
