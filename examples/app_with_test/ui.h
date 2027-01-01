/* The UI of the app. main.c shows it in a window, and test_ui.c tests it without a window. */

#ifndef UI_H
#define UI_H

#include <empennage/empennage.h>

/* Adds a label and a button to the screen. A click on the button changes the text of the label. */
emp_result_t create_ui(lv_obj_t *screen);

#endif
