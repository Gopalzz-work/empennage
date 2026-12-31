/* Functions that several tests of the draw module use. */

#ifndef EMP_DRAW_TEST_H
#define EMP_DRAW_TEST_H

#include <lvgl.h>

/* Starts the test app. Its window has a light background that does not depend on a theme. */
void start_test(int32_t width, int32_t height);

/* The coordinates are integers or floats. This depends on LV_USE_FLOAT. */
lv_point_precise_t point_at(int32_t x, int32_t y);

/* Removes all widgets and adds a widget with the size of the window. draw is an event callback that calls the functions
 * lv_draw_... of LVGL. Returns the widget. */
lv_obj_t *start_drawing(lv_event_cb_t draw, void *user_data);

/* Stops the test app and returns the exit code of the test. */
int stop_test(void);

#endif
