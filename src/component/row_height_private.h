/* The height limit of the lists that scroll: the table and the open list of the select. */

#ifndef EMP_ROW_HEIGHT_PRIVATE_H
#define EMP_ROW_HEIGHT_PRIVATE_H

#include <lvgl.h>
#include <stdint.h>

/* LVGL has special values above LV_COORD_MAX, which is 536,870,911. This limit is smaller, because the position of the
 * list in its window is a part of the coordinates also. With 1,000,000 rows, a row can have 500 display pixels. The
 * highest row of the built-in styles has 352: 44 logical pixels at a display scale of 8. */
enum { EMP_CONTENT_HEIGHT_MAX = 500000000 };

/* Returns the largest height of a row, in display pixels, for this number of rows. */
static inline int32_t emp_row_height_max(uint32_t row_count)
{
    return EMP_CONTENT_HEIGHT_MAX / (int32_t)LV_MAX(row_count, 1U);
}

#endif
