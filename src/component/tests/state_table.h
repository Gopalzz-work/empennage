/* The golden images of a component: one image for each theme. Each row is a variant, and each column is a state or a
 * size. Each component test uses it. */

#ifndef EMP_STATE_TABLE_H
#define EMP_STATE_TABLE_H

#include <empennage/component.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct state_table {
    const char *name; /* The images are <name>_light and <name>_dark. */
    const char *const *rows; /* the name of each row */
    size_t row_count;
    int32_t column_width; /* logical pixels, with the space between two columns */
    int32_t row_height;

    /* Makes one component. The table sets its state. */
    lv_obj_t *(*create)(lv_obj_t *parent, size_t row, emp_size_t size, bool disabled);
} state_table_t;

/* Starts the test app, compares both images, and stops the test app. */
void check_state_table(const state_table_t *table);

#endif
