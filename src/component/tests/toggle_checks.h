/* The checks that are equal for the checkbox and the switch. */

#ifndef EMP_TOGGLE_CHECKS_H
#define EMP_TOGGLE_CHECKS_H

#include <empennage/component.h>
#include <lvgl.h>
#include <stdbool.h>

/* The fields of emp_checkbox_desc_t and emp_switch_desc_t */
typedef struct toggle_desc {
    const char *text;
    emp_size_t size;
    bool on;
    bool disabled;
    void (*on_change)(lv_obj_t *toggle, bool on, void *user_data);
    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} toggle_desc_t;

/* The functions of one component */
typedef struct toggle_api {
    const char *image; /* the name of the golden image */
    emp_role_t role;
    lv_obj_t *(*create)(lv_obj_t *parent, const toggle_desc_t *desc); /* desc can be NULL. */
    emp_result_t (*set)(lv_obj_t *toggle, bool on);
    bool (*is_on)(const lv_obj_t *toggle);
} toggle_api_t;

/* The descriptor, the set and get functions and the errors */
void check_toggle(const toggle_api_t *used_api);

/* Input, focus, what the callback can do, and memory. toggle_input_checks.c */
void check_toggle_input(const toggle_api_t *used_api);

#endif
