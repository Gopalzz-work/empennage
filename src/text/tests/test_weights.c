/* The font weights of Tailwind. */

#include "text_test.h"

int main(void)
{
    start_text_app(200, 226, 1.0f);
    int32_t old_width = 0;
    for (uint32_t weight = 100; weight <= 900; weight += 100) {
        const lv_font_t *font = get_font("Inter", weight, 20);
        (void)add_label("Weight Rag 48", font, 4, (int32_t)(weight / 100U - 1U) * 25);
        /* The size 1000 makes the rounding of the widths small. */
        const int32_t width = measure("Weight Rag 48", get_font("Inter", weight, 1000));
        emp_check(width > old_width, "a bolder text is wider");
        old_width = width;
        emp_check(get_font("Inter", weight, 20) == font, "equal arguments give the same font");
    }
    emp_check_image("weights");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
