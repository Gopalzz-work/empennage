/* The parts of the text input: the content (emp_text_input_content.c), the view (emp_text_input_view.c), and the
 * component itself (emp_text_input.c), which handles the events. */

#ifndef EMP_TEXT_INPUT_PRIVATE_H
#define EMP_TEXT_INPUT_PRIVATE_H

#include "component_private.h"

#include <empennage/core.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- emp_text_input.c --- */

/* Returns false for a text input without on_submit. A widget that is not a text input of Empennage can use the key. */
bool emp_text_input_uses_enter(const lv_obj_t *widget);

/* --- emp_text_input_content.c: the text, the cursor and the selection --- */

/* A text with a counter of its users. While a callback of the app reads the text, the callback can change the content or
 * delete the component. A change then makes a new block, and the last user releases the old one. */
typedef struct emp_text_block emp_text_block_t;

/* The text is always valid UTF-8 without control characters. All positions are bytes, and they are always between two
 * characters. A content with all values 0 is valid and empty. */
typedef struct emp_content {
    emp_text_block_t *block; /* NULL: empty */
    size_t length;           /* bytes */
    size_t cursor;
    size_t anchor;       /* The selection is between the anchor and the cursor. If they are equal, nothing is selected. */
    uint32_t max_length; /* characters. 0: no limit */
    uint32_t changes;    /* emp_content_insert and emp_content_erase count each change of the text. */
} emp_content_t;

/* The pointer is valid until the text changes. */
const char *emp_content_text(const emp_content_t *content);

/* Replaces the text and removes the selection. text can be a part of the old text. A cursor at the end stays at the end.
 * In all other cases, the number of characters before the cursor stays the same, if the new text is long enough.
 * Returns EMP_ERROR_LIMIT_REACHED if the text has too many characters. After an error, the content is the same. */
emp_result_t emp_content_set(emp_content_t *content, const char *text);

/* Replaces the selection. Inserts only the characters that fit. If there are none, the content is the same. */
emp_result_t emp_content_insert(emp_content_t *content, const char *text);

/* Removes the selection. If nothing is selected, it removes one character: behind the cursor if forward is true. */
emp_result_t emp_content_erase(emp_content_t *content, bool forward);

/* Moves the cursor. If extend is false, nothing is selected after the move. */
void emp_content_move(emp_content_t *content, size_t position, bool extend);

bool emp_content_has_selection(const emp_content_t *content);
void emp_content_selection(const emp_content_t *content, size_t *start, size_t *end);

/* The next character position. At the end or at the start, it is the same position. */
size_t emp_content_next(const emp_content_t *content, size_t position);
size_t emp_content_previous(const emp_content_t *content, size_t position);

/* Adds a user to the text. The caller releases it with emp_text_block_release. NULL is an empty text. */
emp_text_block_t *emp_content_hold(const emp_content_t *content);
const char *emp_text_block_text(const emp_text_block_t *block);
void emp_text_block_release(emp_text_block_t *block);

/* --- The component --- */

typedef struct text_input {
    emp_component_t component;
    emp_content_t content;
    emp_content_t placeholder;
    bool read_only;
    bool error;
    void (*on_change)(lv_obj_t *input, const char *text, void *user_data);
    void (*on_submit)(lv_obj_t *input, const char *text, void *user_data);

    /* The view */
    lv_obj_t *view;    /* the child that draws the text. NULL after the app deleted it. */
    lv_timer_t *blink; /* only while the component has the focus */
    bool cursor_hidden; /* the dark half of the blink */
    int32_t text_x;     /* the left edge of the text in the view, in the last frame. Negative: the text is scrolled. */
    lv_area_t cursor_area; /* in the last frame */
} text_input_t;

/* --- emp_text_input_view.c: draws the text, the selection and the cursor --- */

/* Makes the view as a child of the widget. */
emp_result_t emp_text_view_create(lv_obj_t *widget, text_input_t *input);

/* The content or the cursor changed. The cursor is visible immediately, and its blink starts again. */
void emp_text_view_refresh(text_input_t *input);

/* Starts or stops the blink of the cursor. */
void emp_text_view_set_focus(text_input_t *input, bool focused);

/* Returns the character position that is nearest to x on the display. */
size_t emp_text_view_position(const text_input_t *input, int32_t x);

/* LVGL deletes the widget with its view. Nothing writes into the data after this call. */
void emp_text_view_release(text_input_t *input);

#endif
