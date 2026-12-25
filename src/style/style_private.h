/* The parts of the style module that its sources share. docs/modules.md describes how they work together. */

#ifndef EMP_STYLE_PRIVATE_H
#define EMP_STYLE_PRIVATE_H

#include <emp_internal/style.h>
#include <empennage/limits.h>
#include <empennage/style.h>
#include <empennage/tokens.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    EMP_STYLE_BLOCK_COUNT = EMP_BLOCK_DISABLED + 1,
    EMP_SHEET_BLOCKS_MAX = 16 /* each combination of hover, focus, pressed and disabled */
};

/* --- emp_palette.c --- */

/* Writes 0xRRGGBB. Returns false if color is not a palette color. */
bool emp_palette_find(uint32_t color, uint32_t *rgb);

/* --- emp_style_tokens.c: the values of the design tokens. Lengths are in logical pixels. --- */

/* A token that is not set or not valid has the value 0. */
float emp_token_spacing(void);
float emp_token_radius(emp_radius_t radius); /* not for EMP_RADIUS_FULL */
float emp_token_blur(emp_blur_t blur);
float emp_token_leading(emp_leading_t leading);    /* a factor of the font size */
float emp_token_tracking(emp_tracking_t tracking); /* a factor of the font size */
emp_text_metrics_t emp_token_text_size(emp_text_size_t text_size);
emp_shadow_values_t emp_token_shadow(emp_shadow_t shadow);
const char *emp_token_font(emp_font_t font);
lv_color32_t emp_token_color(emp_color_t color);

/* Changes EMP_ZERO into 0. */
float emp_number(float value);

/* --- emp_style_fields.c: the table of all fields --- */

typedef enum emp_field_kind {
    EMP_FIELD_NUMBER,     /* 0 or more */
    EMP_FIELD_ANY_NUMBER, /* also negative */
    EMP_FIELD_COUNT,      /* a whole number from 1 to EMP_TRACKS_MAX */
    EMP_FIELD_PERCENT,    /* 0 to 100 */
    EMP_FIELD_SIZE,       /* 0 or more, EMP_FULL, EMP_FRACTION or EMP_FIT */
    EMP_FIELD_TRACKS,     /* an array of tracks */
    EMP_FIELD_COLOR,
    EMP_FIELD_TOKEN,      /* a struct with one uint16_t */
    EMP_FIELD_KEYWORD,    /* an enum */
    EMP_FIELD_SIDES       /* flags of emp_sides_t */
} emp_field_kind_t;

typedef struct emp_field {
    const char *name;
    size_t offset; /* in emp_style_values_t */
    size_t size;
    emp_field_kind_t kind;
    uint32_t first;   /* EMP_FIELD_TOKEN and EMP_FIELD_KEYWORD: the smallest number */
    uint32_t last;    /* EMP_FIELD_TOKEN and EMP_FIELD_KEYWORD: the largest number */
    const char *hint; /* EMP_FIELD_TOKEN, EMP_FIELD_KEYWORD and EMP_FIELD_SIDES: what the field accepts */
    bool no_stretch;  /* The field does not accept EMP_STRETCH. */
} emp_field_t;

/* Returns NULL if no field has this name. */
const emp_field_t *emp_style_find_field(const char *name);

/* Returns NULL if the value is correct. Otherwise it returns what the field accepts. */
const char *emp_style_field_error(const emp_style_values_t *values, const emp_field_t *field);

/* Finds a block by its name in emp_style_t, for example "hover". The base block has no name here. */
bool emp_style_find_block(const char *name, emp_style_block_t *block);

/* Returns EMP_ERROR_INVALID_ARGUMENT if a field has a wrong value, and names the field in the log. */
emp_result_t emp_style_check(const emp_style_t *style);

/* Copies the fields that are set. All other bytes are 0, thus memcmp can compare two copies. */
void emp_style_copy(emp_style_t *copy, const emp_style_t *style);

const emp_style_values_t *emp_style_get_block(const emp_style_t *style, emp_style_block_t block);

/* Writes the fields of a later block over the values. A field for more than one side also replaces the fields for one
 * side. */
void emp_style_replace(emp_style_values_t *values, const emp_style_values_t *later);

/* Returns true if the field is set. offset is its place in emp_style_values_t. */
bool emp_style_has_field(const emp_style_values_t *values, size_t offset);

/* For debug builds: the table contains each field of emp_style_values_t. */
void emp_style_check_table(void);

/* --- emp_style_shared.c: one copy of all equal styles --- */

typedef struct emp_shared_style {
    struct emp_shared_style *next;
    size_t user_count;
    uint32_t hash;
    emp_style_t style; /* made by emp_style_copy */
} emp_shared_style_t;

/* Returns the shared copy of the style. The caller becomes a user and must release it. Returns NULL if there is no
 * memory. */
emp_shared_style_t *emp_shared_style_get(const emp_style_t *style);
void emp_shared_style_release(emp_shared_style_t *shared);

/* Compares the values, but not the names. copy comes from emp_style_copy. */
bool emp_shared_style_has_values(const emp_shared_style_t *shared, const emp_style_t *copy);
bool emp_shared_style_has_name(const emp_shared_style_t *shared, const char *name);

/* --- emp_style_sheet.c: the LVGL styles for a list of styles --- */

/* The text fields that a widget inherits. A value of 0 is not set. LVGL has one property for the font, but a child can
 * set only the weight and inherit the size. Thus Empennage joins these fields itself. */
typedef struct emp_text_values {
    emp_font_t font;
    emp_weight_t weight;
    emp_text_size_t text_size;
    emp_leading_t leading;
    emp_tracking_t tracking;
} emp_text_values_t;

/* All facts that change the LVGL styles. Widgets with equal keys share one sheet. */
typedef struct emp_sheet_key {
    emp_shared_style_t *styles[EMP_STYLES_MAX]; /* A later style is stronger. */
    size_t style_count;
    float scale; /* display pixels for one logical pixel */
    uint32_t width_blocks; /* the value of emp_style_width_blocks */
    bool is_main_part;
    emp_text_values_t inherited;
} emp_sheet_key_t;

/* How a widget changes to a block */
typedef struct emp_block_motion {
    emp_transition_t transition; /* EMP_TRANSITION_NONE if the change is immediate, but never EMP_TRANSITION_UNSET */
    emp_ease_t ease;
    uint32_t duration; /* milliseconds */
    uint32_t delay;    /* milliseconds */
} emp_block_motion_t;

/* The final values for one combination of states */
typedef struct emp_sheet_block {
    lv_state_t states;
    lv_style_t style;
    emp_block_motion_t motion;
    int32_t columns[EMP_TRACKS_MAX + 1]; /* The style has pointers to these lists of tracks. */
    int32_t rows[EMP_TRACKS_MAX + 1];
} emp_sheet_block_t;

typedef struct emp_sheet {
    struct emp_sheet *next;
    size_t user_count;
    emp_sheet_key_t key;
    emp_text_values_t text; /* what the children inherit */
    lv_state_t refresh_states; /* the value of emp_sheet_refresh_states */
    size_t block_count;
    emp_sheet_block_t *blocks;
} emp_sheet_t;

/* Returns the sheet for the key. The caller becomes a user and must release it. The sheet becomes a user of the styles
 * in the key. Returns NULL if there is no memory. */
emp_sheet_t *emp_sheet_get(const emp_sheet_key_t *key);
void emp_sheet_release(emp_sheet_t *sheet);

/* Calculates the values of the sheet again with new design tokens. The LVGL styles keep their addresses.
 * Returns true if the widgets with this sheet only need to be drawn again: the sheet sets the same LVGL properties as
 * before, and no value for the layout, the draw size or a layer is different. The result can be true although a list of
 * tracks has new values, thus the caller also compares the design tokens. */
bool emp_sheet_refill(emp_sheet_t *sheet);

/* Returns the first sheet. The member next of each sheet gives the others. */
emp_sheet_t *emp_sheet_first(void);

/* --- emp_style_callback.c: the callbacks of this module on the widgets --- */

/* A callback that a widget gets */
typedef struct emp_style_callback {
    lv_event_cb_t function;
    lv_event_code_t code;
    void *data;
    void (*release)(lv_obj_t *widget, void *data); /* Runs if LVGL deletes the widget before it has the callback, because
                                                    * the callback then gets no LV_EVENT_DELETE. NULL: nothing to do */
} emp_style_callback_t;

/* Adds the callback to the widget. If a callback of the widget runs now, LVGL gets the new one before the next frame.
 * Until then, the functions below already find it. The styles of the widget then change one more time, and the callback
 * thus sees LV_EVENT_STYLE_CHANGED and a layout. */
emp_result_t emp_style_callback_add(lv_obj_t *widget, const emp_style_callback_t *callback);
void emp_style_callback_remove(lv_obj_t *widget, lv_event_cb_t function, void *data);

/* Returns the number of callbacks, with those that wait. */
uint32_t emp_style_callback_count(lv_obj_t *widget);

/* Returns the data of the callback at this index, or NULL if it has a different function. */
void *emp_style_callback_data(lv_obj_t *widget, uint32_t index, lv_event_cb_t function);

bool emp_style_callback_exists(lv_obj_t *widget, lv_event_cb_t function);

/* Returns true if a callback that is not from this module gets LV_EVENT_STYLE_CHANGED of the widget. */
bool emp_style_callback_waits_for_style(lv_obj_t *widget);

/* No callback waits any more. The widgets that still wait get none. */
void emp_style_callbacks_stop(void);

/* --- emp_style.c --- */

/* Returns the sheet of a part of a widget, or NULL if the part has no styles. */
emp_sheet_t *emp_style_sheet_of(lv_obj_t *widget, lv_part_t part);

/* --- emp_style_blocks.c: which blocks of the styles apply --- */

/* Returns the number of width blocks that apply to the window of this display: 0, or 1 (sm) to 3 (sm, md and lg). */
uint32_t emp_style_width_blocks(const lv_display_t *display);

/* Writes the combinations of states that need their own values, and returns their number. LV_STATE_DEFAULT is the first
 * one. If a combination is not in the list, LVGL uses the combination in the list that has the highest number and
 * contains no other state. */
size_t emp_style_state_list(const emp_sheet_key_t *key, lv_state_t states[EMP_SHEET_BLOCKS_MAX]);

/* Returns true if the block of a style applies for this combination of states and for the window width of the key. */
bool emp_style_block_applies(const emp_sheet_key_t *key, lv_state_t states, emp_style_block_t block);

/* Joins the blocks of all styles in the key for one combination of states. */
void emp_style_join(const emp_sheet_key_t *key, lv_state_t states, emp_style_values_t *values);

/* Returns the block that LVGL uses for these states: the one with the highest number that has the property.
 * LV_STYLE_PROP_INV selects a block for each property, and the result is then never NULL. */
emp_sheet_block_t *emp_sheet_find_block(const emp_sheet_t *sheet, lv_state_t states, lv_style_prop_t property);

/* --- emp_style_refresh.c --- */

/* Returns the states that change the layout or the draw size. LVGL does not always refresh the widget for them, thus it
 * needs lv_obj_refresh_style after a change of one of these states. */
lv_state_t emp_sheet_refresh_states(const emp_sheet_t *sheet);

/* Returns true if a widget only needs to be drawn again after the second style replaced the first one. */
bool emp_style_has_equal_shape(const lv_style_t *first, const lv_style_t *second);

/* Draws all windows again after a change of colors in the LVGL styles. LVGL calculates no layout and no text, which it does
 * after lv_obj_report_style_change. A widget gets LV_EVENT_STYLE_CHANGED only if a callback of the app waits for it. */
void emp_style_draw_all(void);

/* --- Writers: each one writes the LVGL properties of its fields --- */

/* emp_style_space.c: padding and margin */
void emp_write_space(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style);

/* emp_style_look.c: background, border, outline and effects */
void emp_write_look(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style);

/* emp_style_text.c: text */
void emp_write_text(const emp_sheet_key_t *key, const emp_style_values_t *values, lv_style_t *style);

/* Returns the text fields that the children of a widget with these values inherit. */
emp_text_values_t emp_text_join(emp_text_values_t inherited, const emp_style_values_t *values);
bool emp_text_equal(emp_text_values_t first, emp_text_values_t second);

/* emp_style_layout.c: flex, grid, place and size. It receives the block, because LVGL does not copy the arrays of a
 * grid: they must be members of the block. */
void emp_write_layout(const emp_sheet_key_t *key, const emp_style_values_t *values, emp_sheet_block_t *block);

/* --- emp_style_value_text.c: values as text, for emp_style_describe.c and emp_style_read.c --- */

/* Finds the token or the keyword with this name, for example "EMP_RADIUS_MD". Its number is from first to last. Returns 0
 * if there is none. */
uint32_t emp_find_name(const char *name, uint32_t first, uint32_t last);

/* Finds a color by its name, for example "EMP_BLUE_500", but not EMP_RGB. */
bool emp_find_color(const char *name, emp_color_t *color);

/* How a value becomes a text */
typedef enum emp_value_kind {
    /* Numbers. The field and the LVGL value have different texts. */
    EMP_VALUE_STEPS,
    EMP_VALUE_LENGTH, /* also a part of the parent or the size of the content */
    EMP_VALUE_TRACKS,
    /* Numbers. Only the LVGL value has a text. */
    EMP_VALUE_PIXELS,
    EMP_VALUE_COUNT,
    EMP_VALUE_OPACITY,
    EMP_VALUE_SIDES,
    EMP_VALUE_BLUR_WIDTH, /* the width of a shadow in LVGL is two times its blur */
    EMP_VALUE_FONT_HEIGHT,
    /* Only the field has a text. */
    EMP_VALUE_MILLISECONDS,
    EMP_VALUE_TRANSITION,
    EMP_VALUE_EASE,
    EMP_VALUE_WEIGHT,
    EMP_VALUE_LEADING,
    EMP_VALUE_TRACKING,
    EMP_VALUE_FONT,
    EMP_VALUE_TEXT_SIZE,
    EMP_VALUE_TEXT_SIZE_NAME,
    EMP_VALUE_SHADOW,
    EMP_VALUE_BLUR,
    /* A color, and a length with a name */
    EMP_VALUE_COLOR,
    EMP_VALUE_RADIUS,
    /* Keywords. If the field has a text, the LVGL value is not necessary. */
    EMP_VALUE_FLOW,
    EMP_VALUE_FLEX_ALIGN,
    EMP_VALUE_GRID_ALIGN,
    EMP_VALUE_GRADIENT,
    EMP_VALUE_CLIP,
    EMP_VALUE_TEXT_ALIGN,
    EMP_VALUE_DECORATION
} emp_value_kind_t;

/* Writes the value of a field as the app wrote it, for example "4 steps". Writes an empty text if the kind has none.
 * offset is the place of the field in emp_style_values_t. */
void emp_write_field_text(emp_value_kind_t kind, const emp_style_values_t *values, size_t offset, char *text,
                          size_t size);

/* Writes a value of LVGL, for example "16 px". Writes an empty text if the kind has none. scale is the display scale,
 * and opacity is only for a color. */
void emp_write_lvgl_text(emp_value_kind_t kind, lv_style_value_t value, lv_opa_t opacity, float scale, char *text,
                         size_t size);

/* emp_motion.c: the transition to the block. It is not an LVGL property. */
void emp_write_motion(const emp_style_values_t *values, emp_sheet_block_t *block);

/* --- emp_motion.c --- */

/* Returns true if each change must be immediate. */
bool emp_motion_is_reduced(void);

/* Returns the part of the change that is complete after this part of the time. Both are from 0 to 1. */
float emp_ease(emp_ease_t ease, float time);

/* --- emp_transition.c: the changes that run now --- */

emp_result_t emp_transitions_start(void);
void emp_transitions_end(void);

/* The widget has a new state. Starts the transition of the new block, or changes the direction of the transition that
 * runs. The screen must have shown the old values. */
void emp_transition_change_state(lv_obj_t *widget, lv_part_t part, const emp_sheet_t *sheet, lv_state_t old_state);

/* The widget gets its final values immediately. */
void emp_transition_stop(const lv_obj_t *widget, lv_part_t part);
void emp_transition_stop_all(void);

/* Returns the LVGL style with the values of this moment, or NULL if this part of the widget has no transition. */
lv_style_t *emp_transition_overlay(const lv_obj_t *widget, lv_part_t part);

/* --- emp_grid_place.c: the cells for the children of a grid --- */

emp_result_t emp_layout_start(void);

/* If the sheet can make the widget a grid, the function adds an event to it. After each layout, the event places the
 * children that have no cell. */
emp_result_t emp_layout_watch(lv_obj_t *widget, const emp_sheet_t *sheet);

/* Returns true for the function of this event. */
bool emp_layout_is_watch(lv_event_cb_t function);

/* If the sheet can blur the backdrop of the widget, the function adds an event to it. Before each blur, the event sets the
 * corner radius. */
emp_result_t emp_backdrop_watch(lv_obj_t *widget, const emp_sheet_t *sheet);

/* Write the facts that the placement needs. columns and rows are lists of tracks in the form of LVGL. The placement gives
 * copies of them to LVGL. In column and row, the first one is 1, and 0 is not set. */
void emp_grid_write_tracks(lv_style_t *style, const int32_t *columns, const int32_t *rows);
void emp_grid_write_start(lv_style_t *style, int32_t column, int32_t row);

/* --- Lengths --- */

/* Change a length into display pixels. EMP_ZERO gives 0. */
int32_t emp_pixels(const emp_sheet_key_t *key, float logical_pixels);
int32_t emp_steps(const emp_sheet_key_t *key, float steps);

#endif
