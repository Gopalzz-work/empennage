/* The parts of the test app that the sources of the testkit share. */

#ifndef EMP_TEST_APP_PRIVATE_H
#define EMP_TEST_APP_PRIVATE_H

#include <emp_internal/input.h>
#include <empennage/core.h>
#include <lvgl.h>

/* Returns the display of the selected window. Returns NULL if the test app does not run or the window is closed. */
lv_display_t *emp_test_display(void);

/* Sends an event to the selected window. */
emp_result_t emp_test_send(const emp_input_t *input);

#endif
