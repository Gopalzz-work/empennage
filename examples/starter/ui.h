/* The UI of the app. main.c shows it in a window, and test_ui.c tests it without a window. */

#ifndef UI_H
#define UI_H

#include <empennage/empennage.h>

/* Adds a form with a name and an email address to the screen. The app has one form, thus call this function one time. */
emp_result_t create_ui(lv_obj_t *screen);

#endif
