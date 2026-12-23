/* The text input component, for one line of text. */

#ifndef EMPENNAGE_TEXT_INPUT_H
#define EMPENNAGE_TEXT_INPUT_H

#include <empennage/component.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* All texts are UTF-8. The component removes invalid bytes. */
typedef struct emp_text_input_desc {
    const char *text;        /* the first content. NULL: empty */
    const char *placeholder; /* visible while the content is empty. NULL: none */
    uint32_t max_length;     /* characters. 0: no limit */
    emp_size_t size;
    bool read_only; /* The user can select and copy the text, but not change it. */
    bool error;     /* Shows the error state. */
    bool disabled;

    /* The user changed the text. The pointer is valid only during the call. */
    void (*on_change)(lv_obj_t *input, const char *text, void *user_data);
    /* The user pressed Enter. */
    void (*on_submit)(lv_obj_t *input, const char *text, void *user_data);

    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} emp_text_input_desc_t;

/* Makes a text input. component.h has the rules for all create functions. */
lv_obj_t *emp_text_input_create(lv_obj_t *parent, const emp_text_input_desc_t *desc);

/* Returns EMP_ERROR_LIMIT_REACHED if the text has more than max_length characters. */
emp_result_t emp_text_input_set_text(lv_obj_t *input, const char *text);

/* The pointer is valid until the text changes. Returns an empty text if the object is a different component. */
const char *emp_text_input_text(const lv_obj_t *input);

/* Shows or removes the error state. */
emp_result_t emp_text_input_set_error(lv_obj_t *input, bool error);

#ifdef __cplusplus
}
#endif

#endif
