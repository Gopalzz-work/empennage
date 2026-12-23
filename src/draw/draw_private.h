/* The parts of the draw module that its sources share. */

#ifndef EMP_DRAW_PRIVATE_H
#define EMP_DRAW_PRIVATE_H

#include <emp_internal/gpu.h>
#include <lvgl.h>

/* --- Frames, in emp_vulkan_driver.c --- */

/* The image that a pass draws into */
typedef struct emp_draw_surface {
    emp_gpu_texture_t *texture; /* NULL: the image of the display */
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

/* bytes. Each vertex shader has one vec2 as its push constants: the size of one pixel of the image, if the image goes
 * from -1 to 1. */
enum { EMP_DRAW_PUSH_CONSTANTS_SIZE = 8 };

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
 * with the same pipeline and texture. */
void emp_draw_add(emp_draw_frame_t *frame, const emp_gpu_pipeline_t *pipeline, const emp_gpu_texture_t *texture,
                  const void *item, size_t size);

/* Records the draw command for the items that wait. emp_draw_add and emp_draw_pass_end call it. */
void emp_draw_flush(emp_draw_frame_t *frame);

/* Call it at the end of each frame. If the frame had more items than emp_gpu_instances accepts, it writes one error with
 * the number of missing items. */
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

/* The gradient goes through the area of the shape. Returns false if the renderer does not support it. */
bool emp_draw_gradient(const lv_grad_dsc_t *gradient, const lv_area_t *area, lv_opa_t opa, emp_draw_color_t *color);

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

/* --- Lines, arcs and triangles, in emp_draw_line.c --- */

emp_result_t emp_draw_lines_start(void);
void emp_draw_lines_stop(void);

/* The points in these descriptors are positions on the display. */

bool emp_draw_line(emp_draw_frame_t *frame, const lv_draw_line_dsc_t *line, const lv_area_t *clip);
bool emp_draw_arc(emp_draw_frame_t *frame, const lv_draw_arc_dsc_t *arc, const lv_area_t *area, const lv_area_t *clip);
bool emp_draw_triangle(emp_draw_frame_t *frame, const lv_draw_triangle_dsc_t *triangle, const lv_area_t *clip);

#endif
