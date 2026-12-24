/* The LVGL configuration of the app. */

#ifndef LV_CONF_H
#define LV_CONF_H

/* Empennage needs this value. */
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CUSTOM
#define LV_DRAW_LAYER_SIMPLE_BUF_SIZE (128 * 1024 * 1024)

/* This value is different from the Empennage configuration. main.c examines it. */
#define LV_DEF_REFR_PERIOD 17

#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0

#endif
