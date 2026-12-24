/* Parts that the pages share. After an error, a function returns NULL or false. Each function accepts a parent that is
 * NULL and then also returns an error. Thus a page checks only its last step. */

#ifndef GALLERY_TOOLS_H
#define GALLERY_TOOLS_H

#include <empennage/empennage.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>

/* --- Errors. A page checks only its last step, thus the gallery keeps the error of the first step that failed. --- */

/* Returns true for EMP_OK. Otherwise it keeps the error, if it is the first one. */
bool gallery_check(emp_result_t result);

/* Returns the error of the first step that failed, and forgets it. Call it only after an error. */
emp_result_t gallery_take_error(void);

/* --- Parts --- */

/* Makes a widget that has only this style. It does not react to the mouse and does not scroll. */
lv_obj_t *gallery_add_box(lv_obj_t *parent, const emp_style_t *style);

/* Adds a card with a title. Returns the parent for the samples: a row that wraps. */
lv_obj_t *gallery_add_section(lv_obj_t *page, const char *title);

/* Adds a small text to a section. Returns the parent for the sample below the text. It has space for a focus ring. */
lv_obj_t *gallery_add_cell(lv_obj_t *section, const char *caption);

/* Makes one component. variant is a number of the page, for example a value of emp_button_variant_t. */
typedef lv_obj_t *(*gallery_create_fn_t)(lv_obj_t *parent, size_t variant, emp_size_t size);

/* Adds a section with one variant in each state and size.
 * The mouse and the keyboard focus can be at only one widget. Thus the samples for hover, focus and pressed get their state
 * from the gallery, and the user cannot use them. All other samples react as in each app. */
bool gallery_add_states(lv_obj_t *page, const char *title, gallery_create_fn_t create, size_t variant);

#endif
