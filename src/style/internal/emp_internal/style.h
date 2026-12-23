/* The style module for the theme module and the devtools module. */

#ifndef EMP_INTERNAL_STYLE_H
#define EMP_INTERNAL_STYLE_H

#include <empennage/core.h>
#include <empennage/style.h>
#include <empennage/tokens.h>
#include <lvgl.h>
#include <stddef.h>

/* Prepares the module. The tokens have no values until emp_style_set_tokens. Only emp_start calls it. */
emp_result_t emp_style_start(const emp_config_t *config);

/* Releases all shared styles. No widget exists at this time. */
void emp_style_stop(void);

/* Replaces the values of all design tokens, and then updates all widgets of all windows. The function copies the
 * values. Each value must be set. Only the theme module calls it. */
emp_result_t emp_style_set_tokens(const emp_tokens_t *tokens);

typedef enum emp_style_block {
    EMP_BLOCK_BASE,
    EMP_BLOCK_SM,
    EMP_BLOCK_MD,
    EMP_BLOCK_LG,
    EMP_BLOCK_HOVER,
    EMP_BLOCK_FOCUS,
    EMP_BLOCK_PRESSED,
    EMP_BLOCK_DISABLED
} emp_style_block_t;

/* One final value of a widget, for the inspector. */
typedef struct emp_style_fact {
    const char *field;       /* the name of the field in emp_style_t */
    const char *style;       /* the name of the style that supplied the value, or an empty text */
    emp_style_block_t block; /* the block that supplied the value */
    char value[64];          /* the value as text, for example "4 steps, 16 px" */
} emp_style_fact_t;

/* Writes the fields that are set on this part of the widget at this time. It does not change the widget. count receives
 * the number of facts. Returns EMP_ERROR_LIMIT_REACHED if it is larger than capacity. */
emp_result_t emp_style_describe(const lv_obj_t *widget, lv_part_t part, emp_style_fact_t *facts, size_t capacity,
                                size_t *count);

#endif
