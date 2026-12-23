/* Golden images of each variant of the label, in both themes. A label has no states and no sizes. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

typedef struct sample {
    emp_label_variant_t variant;
    const char *text;
} sample_t;

static const sample_t samples[] = {
    {EMP_LABEL_TITLE, "Title: Flight plan"},
    {EMP_LABEL_HEADING, "Heading: Departure"},
    {EMP_LABEL_BODY, "Body: The runway is 2400 m long, and the wind comes from the north."},
    {EMP_LABEL_MUTED, "Muted: The last change was yesterday."},
    {EMP_LABEL_CAPTION, "Caption: all times are UTC."},
};

int main(void)
{
    static const emp_style_t list_style = {.flow = EMP_COLUMN, .gap = 3, .pad = 4, .w = EMP_FULL, .h = EMP_FULL};
    static const emp_style_t label_style = {.w = EMP_FULL};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    lv_obj_t *list = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(list);
    emp_check(emp_style_apply(list, &list_style) == EMP_OK, "the list accepts the style");
    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        emp_check(emp_label_create(list, &(emp_label_desc_t){
                                             .text = samples[i].text,
                                             .variant = samples[i].variant,
                                             .style = &label_style,
                                         }) != NULL,
                  "the app creates a label");
    }
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the light theme");
    emp_check_image("label_light");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the dark theme");
    emp_check_image("label_dark");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
