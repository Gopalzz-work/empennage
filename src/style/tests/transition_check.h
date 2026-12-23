/* Helpers for the tests of transitions. */

#ifndef TRANSITION_CHECK_H
#define TRANSITION_CHECK_H

#include <empennage/empennage.h>
#include <stdbool.h>
#include <stdint.h>

/* Starts a windowless app of 320 x 240. */
void start_app(bool reduced_motion);

/* Adds a widget of 100 x 40 below the first place of the mouse, and shows it. */
lv_obj_t *add_widget(const emp_style_t *style);

/* Removes the size of add_widget, thus the size of the style applies. */
void use_style_size(lv_obj_t *widget);

/* The background as 0xRRGGBB */
uint32_t background(const lv_obj_t *widget);

/* Moves the mouse over the widget of add_widget, or away from it. */
void point_at_widget(bool over_widget);

void run(uint32_t milliseconds);

/* Returns true if the difference is 1 or less. */
bool is_near(int32_t value, int32_t expected);

/* The number of timers that are not paused */
uint32_t count_timers(void);

/* Checks that the app draws nothing, allocates nothing and waits for no timer. */
void check_idle(void);

#endif
