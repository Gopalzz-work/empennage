/* The parts of the draw module that its sources share. */

#ifndef EMP_DRAW_PRIVATE_H
#define EMP_DRAW_PRIVATE_H

#include <emp_internal/gpu.h>
#include <emp_internal/text.h>
#include <lvgl.h>

/* --- Frames, in emp_vulkan_driver.c --- */

/* The image that a pass draws into */
typedef struct emp_draw_surface {
    /* NULL only for the image of the display. Each layer has a texture, and its pixels can be transparent. Thus text with
     * subpixels is possible only without a texture, and the text in a layer is grayscale. */
    emp_gpu_texture_t *texture;
    uint32_t width; /* the size of the image in pixels */
    uint32_t height;
    lv_point_t origin; /* the position of its top left corner on the display */
    VkRect2D area;     /* The pass changes only these pixels of the image. */
} emp_draw_surface_t;

/* The frame that the renderer records for one display */
typedef struct emp_draw_frame {
    emp_gpu_frame_t gpu;
    emp_draw_surface_t surface; /* the image of the active pass, or of the last pass */
    bool in_pass;
    emp_subpixel_t pixel_order; /* for the text of the display. EMP_SUBPIXEL_OFF: grayscale text */
} emp_draw_frame_t;

/* Returns the frame of the display. Its active pass draws into the layer: into the image of the display, or into the
 * texture of a child layer. Starts the frame and the pass if necessary. Returns NULL after an error: the frame then shows
 * nothing new. */
emp_draw_frame_t *emp_draw_frame(const lv_layer_t *layer);

/* Changes an area of LVGL, which contains its last row and column, to an area of Vulkan. */
VkRect2D emp_draw_area(const lv_area_t *area);

/* Destroys all objects of the GPU, starts Vulkan again and makes the objects again. After an error, the caller can call the
 * function again with a new instance of Vulkan. Until it succeeds, the displays draw nothing. LVGL must not draw now. */
emp_result_t emp_draw_restart(bool new_instance);

/* Marks all pixels of all displays as changed. LVGL must not draw now. */
void emp_draw_all_displays(void);

/* Returns true if the user can see a window. */
bool emp_draw_has_visible_window(void);

/* --- Repair after an error, in emp_draw_repair.c --- */

emp_result_t emp_draw_repair_start(void);
void emp_draw_repair_stop(void);

/* Draws all displays again later. For an error, the renderer also makes all of its objects again. EMP_OK: a frame is
 * incomplete. A call in a frame is permitted. */
void emp_draw_repair_later(emp_result_t error);

/* Returns true from an error until the renderer made all objects again. The GPU has no valid objects then. */
bool emp_draw_waits_for_restart(void);

/* Returns the error after too many failed tries, one time. */
emp_result_t emp_draw_take_final_error(void);

/* Call it at the end of each frame. While a window is visible, the renderer asks the GPU from time to time if it still
 * works. */
void emp_draw_check_later(void);

/* --- The LVGL draw unit, in emp_draw_unit.c --- */

/* Adds the draw unit to LVGL. LVGL deletes it at its stop. */
emp_result_t emp_draw_unit_start(void);

/* The draw unit stays in LVGL, but it takes no draw tasks. */
void emp_draw_unit_stop(void);

/* --- What the renderer does not support, in emp_draw_unsupported.c --- */

/* All reasons can be in the log again. */
void emp_draw_unsupported_start(void);

/* A debug build writes one error to the log for each reason. Each call has its own string literal, for example "a gradient with
 * more than two colors". The caller draws nothing. */
void emp_draw_unsupported(const char *reason);

/* --- Passes and the batch, in emp_draw_batch.c --- */

/* bytes. Each vertex shader has one vec2 as its push constants: the size of one pixel of the image, if the image goes
 * from -1 to 1. */
enum { EMP_DRAW_PUSH_CONSTANTS_SIZE = 8 };

emp_result_t emp_draw_batch_start(void);

/* A pipeline that the first frame with an item for it makes */
typedef struct emp_draw_pipeline {
    /* The file with the pipeline sets the shaders, the attributes and the blend mode. The other values are equal for all
     * pipelines of this module, and emp_draw_pipeline_make adds them. */
    emp_gpu_pipeline_desc_t desc;
    emp_gpu_pipeline_t *made; /* NULL: no frame used the pipeline since the start or the last driver reset. */
    emp_result_t error;       /* the result of the last try */
    uint32_t failed_frame;    /* the frame of the error */
} emp_draw_pipeline_t;

/* Makes the pipeline if it does not exist. A call in a pass is permitted. emp_draw_add calls it, thus a file calls it only
 * if it must know the result before it draws. After an error in a frame, the function returns the same error until the end of
 * the frame, and the renderer then draws the frame again. */
emp_result_t emp_draw_pipeline_make(emp_draw_pipeline_t *pipeline);

/* The next use makes the pipeline again. */
void emp_draw_pipeline_destroy(emp_draw_pipeline_t *pipeline);

/* Starts to draw into the image. If clear is true, its area is transparent first. No other pass is active. */
void emp_draw_pass_begin(emp_draw_frame_t *frame, const emp_draw_surface_t *surface, bool clear);

/* Records the items that wait and ends the pass, if one is active. The image keeps its content. The functions of the gpu
 * module for textures work only outside a pass, thus a file calls this function before it writes a texture. */
void emp_draw_pass_end(emp_draw_frame_t *frame);

/* Continues to draw into the image of the last pass. */
void emp_draw_pass_resume(emp_draw_frame_t *frame);

/* Draws one item in the active pass, after all earlier items. item is the instance data of the pipeline. texture is NULL
 * if the shader reads none. The function copies the item, and one draw command draws all items that follow each other
 * with the same pipeline and texture. The first item makes the pipeline. After an error, the item is not visible in this
 * frame. */
void emp_draw_add(emp_draw_frame_t *frame, emp_draw_pipeline_t *pipeline, const emp_gpu_texture_t *texture,
                  const void *item, size_t size);

/* Records the draw command for the items that wait. emp_draw_add and emp_draw_pass_end call it. */
void emp_draw_flush(emp_draw_frame_t *frame);

/* Call it at the end of each frame. If emp_gpu_instances had no memory for some items, it writes one error with the number of
 * missing items. */
void emp_draw_batch_end(void);

/* Writes x, y, width and height of the pixels that are in both areas. Returns false if there are none. */
bool emp_draw_visible(const lv_area_t *bounds, const lv_area_t *clip, float visible[4]);

/* --- Colors, in emp_draw_color.c --- */

/* The color of each pixel of a shape. The vertex data contains it in this form. */
typedef struct emp_draw_color {
    uint8_t start[4]; /* red, green, blue and alpha. The color is not multiplied by its alpha. */
    uint8_t end[4];
    float gradient[3]; /* The position between start and end is x * [0] + y * [1] + [2]. */
} emp_draw_color_t;

/* The software renderer of LVGL draws an opacity of LV_OPA_MAX or more as full opacity. */
uint8_t emp_draw_opacity(uint32_t opa);

emp_draw_color_t emp_draw_plain_color(lv_color_t color, lv_opa_t opa);

/* The gradient goes through the area of the shape. If the renderer does not support it, the function reports this and returns
 * false. */
bool emp_draw_gradient(const lv_grad_dsc_t *gradient, const lv_area_t *area, lv_opa_t opa, emp_draw_color_t *color);

/* --- Boxes, borders and shadows, in emp_draw_box.c --- */

/* Makes the pipeline of the boxes. The background of a window is a box, thus each app needs it. */
emp_result_t emp_draw_boxes_start(void);
void emp_draw_boxes_stop(void);

/* The functions of the shapes have equal arguments: the frame, the LVGL descriptor, the area of the shape and the area
 * that it can change. The areas are in pixels of the image that the pass draws into. If the renderer does not support a value,
 * they draw nothing and call emp_draw_unsupported. */

void emp_draw_fill(emp_draw_frame_t *frame, const lv_draw_fill_dsc_t *fill, const lv_area_t *area,
                   const lv_area_t *clip);

/* An outline is a border around a larger area. */
void emp_draw_border(emp_draw_frame_t *frame, const lv_draw_border_dsc_t *border, const lv_area_t *area,
                     const lv_area_t *clip);

void emp_draw_box_shadow(emp_draw_frame_t *frame, const lv_draw_box_shadow_dsc_t *shadow, const lv_area_t *area,
                         const lv_area_t *clip);

/* Makes the pixels outside a rounded box transparent. The area in the descriptor is a position on the display. LVGL calls
 * it only for a layer. */
void emp_draw_mask(emp_draw_frame_t *frame, const lv_draw_mask_rect_dsc_t *mask, const lv_area_t *area,
                   const lv_area_t *clip);

/* --- Lines, arcs and triangles, in emp_draw_line.c --- */

void emp_draw_lines_stop(void);

/* The points in these descriptors are positions on the display. */

void emp_draw_line(emp_draw_frame_t *frame, const lv_draw_line_dsc_t *line, const lv_area_t *clip);
void emp_draw_arc(emp_draw_frame_t *frame, const lv_draw_arc_dsc_t *arc, const lv_area_t *area, const lv_area_t *clip);
void emp_draw_triangle(emp_draw_frame_t *frame, const lv_draw_triangle_dsc_t *triangle, const lv_area_t *clip);

/* --- Blur, in emp_draw_blur.c --- */

void emp_draw_blur_stop(void);

/* Blurs the pixels that are already in the image of the layer. If a pipeline is missing after an error, they do not change. */
void emp_draw_blur(emp_draw_frame_t *frame, const lv_draw_blur_dsc_t *blur, const lv_area_t *area,
                   const lv_area_t *clip);

/* --- Images, in emp_draw_image.c --- */

/* An image in a part of a texture. The colors are multiplied by their alpha. */
typedef struct emp_draw_pixels {
    const emp_gpu_texture_t *texture;
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    bool has_color; /* false: only the alpha is valid. The image gets the color of the LVGL descriptor. */
} emp_draw_pixels_t;

void emp_draw_images_stop(void);

void emp_draw_image(emp_draw_frame_t *frame, const lv_draw_image_dsc_t *image, const lv_area_t *area,
                    const lv_area_t *clip);

/* As emp_draw_image, for pixels that are already in a texture. The function does not use the source in the descriptor. */
void emp_draw_pixels(emp_draw_frame_t *frame, const emp_draw_pixels_t *pixels, const lv_draw_image_dsc_t *image,
                     const lv_area_t *area, const lv_area_t *clip);

/* --- The textures of the images, in emp_draw_image_store.c --- */

/* Returns the pixels of an image source of LVGL, or NULL after an error. The function reads the source only if it is
 * necessary, and it ends and resumes the pass to write the texture. The result is valid until the next call.
 *
 * The pixels in the texture are valid until one of these events:
 *   - The app calls lv_image_cache_drop for the source, or for all sources.
 *   - The descriptor of a variable has a different size, format or data address.
 *   - can_change is true, and a new frame starts. The app can change these pixels at any time.
 * The store removes the images with the oldest use if it is full. */
const emp_draw_pixels_t *emp_draw_find_image(emp_draw_frame_t *frame, const void *source, bool can_change);

/* The next use of the source reads it again. NULL: all sources. The function reads the start of the source to know its kind, thus
 * the call must come before the release of its memory. docs/renderers.md gives the app the same rule. */
void emp_draw_forget_image(const void *source);

/* Call it at the end of each frame. It releases the memory of images that are not valid. */
void emp_draw_image_store_end(void);

void emp_draw_image_store_stop(void);

/* --- Textures to draw into, in emp_draw_texture_pool.c --- */

typedef struct emp_draw_pool_texture {
    emp_gpu_texture_t *texture;
    uint32_t width;
    uint32_t height;
    const void *user;    /* NULL: the texture is free. */
    uint32_t last_frame; /* the last frame that used the texture */
} emp_draw_pool_texture_t;

/* Gives a texture with this size or a larger size to the user. The address of an object identifies the user. The texture
 * contains old pixels, thus the first pass clears it. Returns NULL if the GPU has no space. */
const emp_draw_pool_texture_t *emp_draw_take_texture(const void *user, uint32_t width, uint32_t height);

/* Returns NULL if the user has no texture. */
const emp_draw_pool_texture_t *emp_draw_find_texture(const void *user);

/* The items that already use the texture stay correct. A user without a texture is permitted. */
void emp_draw_return_texture(const void *user);

/* Call it at the end of each frame. It destroys textures that nobody used for a long time. */
void emp_draw_texture_pool_end(void);

void emp_draw_texture_pool_stop(void);

/* --- Layers, in emp_draw_layer.c --- */

/* Writes the texture of a child layer, and if the layer is new. Returns false if the GPU has no space. */
bool emp_draw_layer_surface(const lv_layer_t *layer, emp_draw_surface_t *surface, bool *is_new);

/* Draws a completed layer into its parent layer. The source in the descriptor is the layer. */
void emp_draw_layer(emp_draw_frame_t *frame, const lv_draw_image_dsc_t *image, const lv_area_t *area,
                    const lv_area_t *clip);

/* --- Image sources, in emp_draw_image_source.c --- */

/* The pixels of an image source, with 4 bytes red, green, blue and alpha for each pixel. The colors are multiplied by
 * their alpha. */
typedef struct emp_draw_source_pixels {
    const uint8_t *bytes; /* without padding between the rows */
    uint32_t width;
    uint32_t height;
    bool has_color; /* as in emp_draw_pixels_t */
} emp_draw_source_pixels_t;

/* Returns true if the app can change the pixels at any time, without a message to LVGL: the pixels of a canvas and of a draw
 * buffer. */
bool emp_draw_can_change(const lv_draw_image_dsc_t *image);

/* Reads a file or a variable with the image decoders of LVGL. Returns false after an error. If LVGL cannot read it, or if the
 * renderer does not support its color format, the function calls emp_draw_unsupported. The bytes are valid until the next call or emp_draw_release_source_pixels. */
bool emp_draw_read_source(const void *source, emp_draw_source_pixels_t *pixels);

/* Releases the memory for the bytes. */
void emp_draw_release_source_pixels(void);

/* --- Text, in emp_draw_text.c --- */

emp_result_t emp_draw_text_start(void);
void emp_draw_text_stop(void);

/* A glyph with an image. Its positions are pixels of the image that the pass draws into. */
typedef struct emp_draw_glyph {
    lv_font_glyph_dsc_t *source; /* It has the font and the number of the glyph. */
    lv_draw_buf_t *buffer;       /* memory for emp_draw_lvgl_glyph_image */
    lv_point_t pen;              /* the start of the glyph on the baseline */
    lv_point_t pivot;            /* the center of the rotation */
    int32_t rotation;            /* 0.1 degrees, clockwise */
    lv_color_t color;
    lv_opa_t opa;
} emp_draw_glyph_t;

/* Returns false if the glyph texture does not have the image. The caller then calls emp_draw_make_glyph and tries it
 * again. */
bool emp_draw_glyph(emp_draw_frame_t *frame, const emp_draw_glyph_t *glyph, const lv_area_t *clip);

/* Makes the image if it is missing. This can end the pass, and the caller must then resume it. Thus make all images of a
 * text before you resume the pass. A full glyph texture can lose other images. */
void emp_draw_make_glyph(emp_draw_frame_t *frame, const emp_draw_glyph_t *glyph);

/* Releases the subpixel images of an order that no display uses now. Call it before a frame begins. */
void emp_draw_text_forget_order(emp_subpixel_t order);

/* Call it at the end of each frame. If images of the frame are missing, it writes one error. */
void emp_draw_text_end(void);

/* In emp_draw_unit.c: gets the image of a glyph from a font that the text module did not make. The pixels are valid until
 * the next call of a function of LVGL. Returns false if the font has no image. */
bool emp_draw_lvgl_glyph_image(const emp_draw_glyph_t *glyph, emp_glyph_image_t *image);

#endif
