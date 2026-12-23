/* The parts of the draw module that its sources share. */

#ifndef EMP_DRAW_PRIVATE_H
#define EMP_DRAW_PRIVATE_H

#include <emp_internal/gpu.h>
#include <lvgl.h>

/* --- Frames, in emp_vulkan_driver.c --- */

/* The frame that the renderer records for one display */
typedef struct emp_draw_frame {
    emp_gpu_frame_t gpu;
    uint32_t width; /* the size of the display in pixels */
    uint32_t height;
} emp_draw_frame_t;

/* Returns the frame of the display. Its active pass draws into the area, which LVGL refreshes now. Starts the frame and
 * the pass if necessary. Returns NULL after an error: the frame then shows nothing new. */
emp_draw_frame_t *emp_draw_frame(lv_display_t *display, const lv_area_t *area);

/* Changes an area of LVGL, which contains its last row and column, to an area of Vulkan. */
VkRect2D emp_draw_area(const lv_area_t *area);

/* --- The LVGL draw unit, in emp_draw_unit.c --- */

/* Adds the draw unit to LVGL. LVGL deletes it at its stop. */
emp_result_t emp_draw_unit_start(void);

/* --- Boxes, in emp_draw_box.c --- */

emp_result_t emp_draw_boxes_start(void);
void emp_draw_boxes_stop(void);

/* Draws a filled rectangle. clip is the area that the box can change. */
void emp_draw_box(emp_draw_frame_t *frame, const lv_area_t *area, const lv_area_t *clip, lv_color_t color,
                  lv_opa_t opa);

/* Records the boxes that wait. Call it before the end of the pass. */
void emp_draw_boxes_flush(emp_draw_frame_t *frame);

#endif
