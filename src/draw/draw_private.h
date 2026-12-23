/* The parts of the draw module that its sources share. */

#ifndef EMP_DRAW_PRIVATE_H
#define EMP_DRAW_PRIVATE_H

#include <emp_internal/gpu.h>
#include <emp_internal/text.h>
#include <lvgl.h>

/* --- Frames, in emp_vulkan_driver.c --- */

/* The image that a pass draws into */
typedef struct emp_draw_surface {
    emp_gpu_texture_t *texture; /* NULL: the image of the display. Only this image is always opaque for the user. */
    uint32_t width;             /* the size of the image in pixels */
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

/* Returns the frame of the display. Its active pass draws into the area, which LVGL refreshes now. Starts the frame and
 * the pass if necessary. Returns NULL after an error: the frame then shows nothing new. */
emp_draw_frame_t *emp_draw_frame(lv_display_t *display, const lv_area_t *area);

/* Changes an area of LVGL, which contains its last row and column, to an area of Vulkan. */
VkRect2D emp_draw_area(const lv_area_t *area);

/* --- The LVGL draw unit, in emp_draw_unit.c --- */

/* Adds the draw unit to LVGL. LVGL deletes it at its stop. */
emp_result_t emp_draw_unit_start(void);

/* --- Passes and the batch, in emp_draw_batch.c --- */

emp_result_t emp_draw_batch_start(void);

/* Starts to draw into the image. If clear is true, its area is transparent first. No other pass is active. */
void emp_draw_pass_begin(emp_draw_frame_t *frame, const emp_draw_surface_t *surface, bool clear);

/* Records the items that wait and ends the pass, if one is active. The image keeps its content. The functions of the gpu
 * module for textures work only outside a pass, thus a file calls this function before it writes a texture. */
void emp_draw_pass_end(emp_draw_frame_t *frame);

/* Continues to draw into the image of the last pass. */
void emp_draw_pass_resume(emp_draw_frame_t *frame);

/* Draws one item in the active pass, after all earlier items. item is the instance data of the pipeline. texture is NULL
 * if the shader reads none. The function copies the item, and one draw command draws all items that follow each other
 * with the same pipeline and texture. Each pipeline has one vec2 as its push constants: 2 / size of the image. */
void emp_draw_add(emp_draw_frame_t *frame, const emp_gpu_pipeline_t *pipeline, const emp_gpu_texture_t *texture,
                  const void *item, size_t size);

/* Records the draw command for the items that wait. emp_draw_add and emp_draw_pass_end call it. */
void emp_draw_flush(emp_draw_frame_t *frame);

/* Call it at the end of each frame. If the frame had more items than emp_gpu_instances accepts, it writes one error with
 * the number of missing items. */
void emp_draw_batch_end(void);

/* --- Boxes, borders and shadows, in emp_draw_box.c --- */

emp_result_t emp_draw_boxes_start(void);
void emp_draw_boxes_stop(void);

/* The functions of the shapes have equal arguments: the frame, the LVGL descriptor, the area of the shape and the area
 * that it can change. The areas are in pixels of the image that the pass draws into. The functions return false if the
 * renderer does not support a value. */

bool emp_draw_fill(emp_draw_frame_t *frame, const lv_draw_fill_dsc_t *fill, const lv_area_t *area,
                   const lv_area_t *clip);

/* An outline is a border around a larger area. */
bool emp_draw_border(emp_draw_frame_t *frame, const lv_draw_border_dsc_t *border, const lv_area_t *area,
                     const lv_area_t *clip);

bool emp_draw_box_shadow(emp_draw_frame_t *frame, const lv_draw_box_shadow_dsc_t *shadow, const lv_area_t *area,
                         const lv_area_t *clip);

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
