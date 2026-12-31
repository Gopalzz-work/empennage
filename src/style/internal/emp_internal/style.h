/* The style module for the theme module and the devtools module. */

#ifndef EMP_INTERNAL_STYLE_H
#define EMP_INTERNAL_STYLE_H

#include <empennage/core.h>
#include <empennage/limits.h>
#include <empennage/style.h>
#include <empennage/tokens.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>

/* Prepares the module. The tokens have no values until emp_style_set_tokens. Only emp_start calls it. */
emp_result_t emp_style_start(const emp_config_t *config);

/* Facts of LVGL that only the draw module can read. widget_use.h describes them. Only emp_start calls the function, before
 * emp_style_start. */
typedef struct emp_widget_facts {
    bool (*runs_callback)(const lv_obj_t *widget);
    bool (*is_deleting)(const lv_obj_t *widget);
    bool (*is_removed)(const lv_event_dsc_t *callback);
    bool (*gets_event)(const lv_event_dsc_t *callback, lv_event_code_t code);
} emp_widget_facts_t;
void emp_style_set_widget_facts(const emp_widget_facts_t *facts);

/* Releases all shared styles. The windows are closed, but widgets on a display that the app made with LVGL can still
 * exist. They lose their styles. */
void emp_style_stop(void);

/* Replaces the values of all design tokens, and then updates all widgets of all windows. The function copies the
 * values. Each value must be set. Only the theme module calls it. */
emp_result_t emp_style_set_tokens(const emp_tokens_t *tokens);

/* As emp_color_resolve, but it also works while Empennage starts. value is not NULL. */
emp_result_t emp_color_value(emp_color_t color, lv_color32_t *value);

/* Applies the styles in this order. The final styles, their order and the result are the same as with one call of
 * emp_style_apply for each style, but the widget changes only one time. A component uses it for its own styles.
 * - If the widget already has a style of the list, or if the list has it two times, the last place counts.
 * - A count of 0 changes nothing and returns EMP_OK. styles can then be NULL.
 * - The first style with an error gives the result: EMP_ERROR_INVALID_ARGUMENT for NULL or a wrong value, and
 *   EMP_ERROR_LIMIT_REACHED if the widget then has more than EMP_STYLES_MAX styles. After an error, the widget does not
 *   have the earlier styles of the list either. */
emp_result_t emp_style_apply_list(lv_obj_t *widget, const emp_style_t *const *styles, size_t count);

/* Returns true if a transition of a widget runs now or waits for its delay. */
bool emp_style_has_transition(void);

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

/* --- For the inspector. These functions are in the library only if EMP_BUILD_DEVTOOLS is on. --- */

/* Who supplied a value */
typedef enum emp_style_source {
    EMP_SOURCE_STYLE, /* a style of Empennage */
    EMP_SOURCE_LOCAL, /* a local LVGL style, for example from lv_obj_set_style_pad_top */
    EMP_SOURCE_LVGL   /* the LVGL theme, the class of the widget, or an LVGL style that the app added */
} emp_style_source_t;

/* One final value of a widget. field, source, inherited, changing and value are always valid.
 * EMP_SOURCE_STYLE: style and block are also valid. For an inherited value, they name the style and the block of the
 * parent.
 * EMP_SOURCE_LOCAL and EMP_SOURCE_LVGL: style is an empty text, and block is EMP_BLOCK_BASE. Do not show them. */
typedef struct emp_style_fact {
    const char *field;         /* the name of the field in emp_style_t. A field for one side is the result of the fields
                                * for more sides, for example pad_t of pad. If Empennage has no field, it is the name of
                                * the LVGL property, for example bg_opa. */
    const char *style;         /* the name of the style, or "(no name)" */
    emp_style_source_t source;
    emp_style_block_t block;
    bool inherited;            /* The value comes from a parent. */
    bool changing;             /* A transition runs. value is the value on the screen, and the source supplied the end
                                * of the transition. */
    char value[64];            /* the value as text, for example "4 steps, 16 px". Pixels are logical pixels. */
} emp_style_fact_t;

/* Writes the final values of this part of the widget at this time, in the order of the fields in emp_style_t. A value
 * that nothing supplied is not a fact. A part that is not LV_PART_MAIN has no facts for inherited values. The function
 * does not change the widget. count receives the number of facts. Returns EMP_ERROR_LIMIT_REACHED if it is larger than
 * capacity. The texts are valid until the next change of the styles.
 *
 * LVGL does not tell which one of its own styles supplied a value. If two of them have the same value, the source can
 * be the weaker one, and inherited can be true for a value that the widget has itself. A style of Empennage is always
 * exact. */
emp_result_t emp_style_describe(const lv_obj_t *widget, lv_part_t part, emp_style_fact_t *facts, size_t capacity,
                                size_t *count);

/* Writes the names of the styles that the app applied to this part, the strongest one last. No name is NULL: a style
 * without a name has the text "(no name)". count receives 0 if the part has no style of Empennage. */
emp_result_t emp_style_names(const lv_obj_t *widget, lv_part_t part, const char *names[EMP_STYLES_MAX], size_t *count);


/* --- For the MCP server. The functions below are in the library only if EMP_BUILD_DEVTOOLS is on. --- */

/* One value of a style as an agent writes it: a number, or a text in the form of C, for example "EMP_FULL",
 * "EMP_FRACTION(1, 2)", "EMP_RGB(0x2B7FFF)" or "EMP_SIDE_TOP | EMP_SIDE_LEFT". */
typedef struct emp_style_input {
    const char *text; /* NULL: number is the value */
    double number;
} emp_style_input_t;

/* Sets one field of a style.
 * - block is the name of a block, for example "hover". NULL is the base block.
 * - field is the name of the field, for example "pad". "bg.opacity" and "bg.mix" set a member of a color.
 * - index is the place in col_tracks and row_tracks, and 0 for all other fields.
 * Returns EMP_ERROR_INVALID_ARGUMENT if a name or the value is wrong. error then contains a sentence that names it. */
emp_result_t emp_style_read_field(emp_style_t *style, const char *block, const char *field, size_t index,
                                  emp_style_input_t input, char *error, size_t error_size);

/* As emp_style_remove, but a style with equal values and a different name stays. Returns EMP_ERROR_INVALID_ARGUMENT without
 * a log message if the widget does not have the style. */
emp_result_t emp_style_remove_named(lv_obj_t *widget, const emp_style_t *style);

/* Returns true if a field has a wrong value. text then contains a sentence that names it. */
bool emp_style_has_error(const emp_style_t *style, char *text, size_t size);

/* Writes the name of a token of tokens.h, for example "EMP_RADIUS_MD". token is the number in the struct. */
bool emp_token_name(uint32_t token, char *text, size_t size);

/* Writes the name of a color without its opacity and its mix, for example "EMP_PRIMARY". */
void emp_color_name(emp_color_t color, char *text, size_t size);

#endif
