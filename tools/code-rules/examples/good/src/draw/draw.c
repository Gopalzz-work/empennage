/* The draw module can include private LVGL headers. */

#include <lvgl.h>
#include <src/draw/lv_draw_private.h>

size_t emp_example_draw(void);

size_t emp_example_draw(void)
{
    return sizeof(lv_draw_unit_t);
}
