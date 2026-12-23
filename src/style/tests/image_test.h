/* The functions that the image tests of the style module share. */

#ifndef EMP_STYLE_IMAGE_TEST_H
#define EMP_STYLE_IMAGE_TEST_H

#include <empennage/style.h>
#include <lvgl.h>
#include <stdint.h>

/* Starts an empty screen without the styles of the LVGL theme. */
lv_obj_t *clear_screen(void);

lv_obj_t *add_box(lv_obj_t *parent, const emp_style_t *style, int32_t x, int32_t y, int32_t width, int32_t height);

#endif
