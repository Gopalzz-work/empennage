/* The text input component, for one line of text. */

#ifndef EMPENNAGE_TEXT_INPUT_H
#define EMPENNAGE_TEXT_INPUT_H

#include <empennage/component.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* All texts are UTF-8. The component changes each text for its one line, also a text that the user pastes:
 * - Invalid bytes and control characters are removed.
 * - Each tab and each line end becomes one space. Line ends at the end of the text are removed.
 *
 * The user can use the mouse, the arrow keys, Home and End to move the cursor, and Shift with them to select. The
 * clipboard keys are Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A. The width is the width of the parent. To change it, set w in a
 * style. text_align moves a text that is shorter than the component. */
typedef struct emp_text_input_desc {
    const char *text;        /* the first content. NULL: empty */
    const char *placeholder; /* visible while the content is empty. NULL: none */
    uint32_t max_length;     /* characters, not bytes. 0: no limit. The user can insert only the part that fits. If the
                              * first content is longer, the error is EMP_ERROR_LIMIT_REACHED. The number does not
                              * include the bytes and characters that the component removes. */
    emp_size_t size;
    bool read_only; /* The user can select and copy the text, but not change it. */
    bool error;     /* Shows the error state. Its colors are stronger than those of style. */
    bool disabled;

    /* The user changed the text. The pointer is valid only during the call, also if the callback changes the text or
     * deletes the text input. */
    void (*on_change)(lv_obj_t *input, const char *text, void *user_data);
    /* The user pressed Enter. A held key is one call. The pointer is valid as in on_change. */
    void (*on_submit)(lv_obj_t *input, const char *text, void *user_data);

    const emp_style_t *style;
    const char *accessible_name; /* NULL: the placeholder. If there is none, the log has a warning. The name does not
                                  * follow the content. */
    void *user_data;
} emp_text_input_desc_t;

/* Makes a text input. component.h has the rules for all create functions. */
lv_obj_t *emp_text_input_create(lv_obj_t *parent, const emp_text_input_desc_t *desc);

/* Replaces the text and does not call on_change, thus on_change can call it. NULL is an empty text. A cursor at the end
 * stays at the end, and each other cursor stays behind the same number of characters.
 * Returns EMP_ERROR_LIMIT_REACHED if the text has more than max_length characters. The text then does not change. */
emp_result_t emp_text_input_set_text(lv_obj_t *input, const char *text);

/* The pointer is valid until the text changes. Returns an empty text if the object is a different component. */
const char *emp_text_input_text(const lv_obj_t *input);

/* Shows or removes the error state. */
emp_result_t emp_text_input_set_error(lv_obj_t *input, bool error);

#ifdef __cplusplus
}
#endif

#endif
