/* Styles: one constant struct describes the appearance and the layout of a widget. */

#ifndef EMPENNAGE_STYLE_H
#define EMPENNAGE_STYLE_H

#include <empennage/core.h>
#include <empennage/limits.h>
#include <empennage/tokens.h>
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Example:
 *
 *     static const emp_style_t save_button = {
 *         .flow = EMP_ROW, .gap = 4, .pad = 4, .bg = EMP_BLUE_500,
 *         .hover = {.bg = EMP_BLUE_600},
 *     };
 *     emp_result_t result = emp_style_apply(widget, &save_button);
 */

/* --- Numbers --- */

/* A number field accepts a number with the unit of its comment, for example .pad = 4 or .pad = 1.5.
 * If a number is not exact in binary, write the suffix f: 0.1f. */

/* Forces 0 over an earlier style, in each number field. The value 0 itself is "not set". */
#define EMP_ZERO (-1000000.0f)

/* Special sizes, for w, h and their limits only. In a different field, they are an error while the program runs. */
#define EMP_FRACTION(a, b) (1000000.0f + 1000000.0f * (float)(a) / (float)(b)) /* w-1/2: a part of the parent */
#define EMP_FULL EMP_FRACTION(1, 1)                                             /* w-full: the size of the parent */
#define EMP_FIT 3000000.0f                                                      /* w-fit: the size of the content */

/* For col_tracks and row_tracks only: n shares of the free space. */
#define EMP_FR(n) (4000000.0f + (float)(n))

/* The logical window widths of the blocks sm, md and lg */
enum {
    EMP_WIDTH_SM = 640,
    EMP_WIDTH_MD = 768,
    EMP_WIDTH_LG = 1024
};

/* --- Keywords. In each type, 0 is "not set". No two types have the same number, thus emp_style_apply finds a keyword
 * of a different type. --- */

typedef enum emp_flow {
    EMP_FLOW_UNSET = 0,
    EMP_FLOW_NONE = 101, /* No layout. The children use left and top. */
    EMP_ROW,
    EMP_ROW_WRAP,
    EMP_ROW_REVERSE, /* The first child is at the right. LVGL cannot wrap a reverse row or column as CSS does. */
    EMP_COLUMN,
    EMP_COLUMN_WRAP,
    EMP_COLUMN_REVERSE,
    EMP_GRID
} emp_flow_t;

/* The comment of each field names the values that it does not accept. */
typedef enum emp_align {
    EMP_ALIGN_UNSET = 0,
    EMP_START = 201,
    EMP_CENTER,
    EMP_END,
    EMP_STRETCH,
    EMP_BETWEEN,
    EMP_AROUND,
    EMP_EVENLY
} emp_align_t;

typedef enum emp_text_align {
    EMP_TEXT_ALIGN_UNSET = 0,
    EMP_TEXT_LEFT = 301,
    EMP_TEXT_CENTER,
    EMP_TEXT_RIGHT
} emp_text_align_t;

typedef enum emp_decoration {
    EMP_DECORATION_UNSET = 0,
    EMP_NO_UNDERLINE = 401, /* Removes the lines. */
    EMP_UNDERLINE,
    EMP_LINE_THROUGH
} emp_decoration_t;

typedef enum emp_gradient {
    EMP_GRADIENT_UNSET = 0,
    EMP_GRADIENT_NONE = 501,
    EMP_GRADIENT_TO_RIGHT,
    EMP_GRADIENT_TO_LEFT,
    EMP_GRADIENT_TO_BOTTOM,
    EMP_GRADIENT_TO_TOP
} emp_gradient_t;

typedef enum emp_clip {
    EMP_CLIP_UNSET = 0,
    EMP_CLIP_SQUARE = 601, /* LVGL cuts the children at the edges of the widget, but not at its rounded corners. */
    EMP_CLIP_ROUNDED /* The GPU needs more time for this. */
} emp_clip_t;

/* Flags, for example EMP_SIDE_TOP | EMP_SIDE_BOTTOM */
typedef enum emp_sides {
    EMP_SIDES_UNSET = 0,
    EMP_SIDE_TOP = 0x1000,
    EMP_SIDE_RIGHT = 0x2000,
    EMP_SIDE_BOTTOM = 0x4000,
    EMP_SIDE_LEFT = 0x8000,
    EMP_SIDES_ALL = 0xF000,
    EMP_SIDES_NONE = 0x10000
} emp_sides_t;

typedef enum emp_transition {
    EMP_TRANSITION_UNSET = 0,
    EMP_TRANSITION_NONE = 701, /* The change is immediate. */
    EMP_TRANSITION_COLORS,
    EMP_TRANSITION_OPACITY,
    EMP_TRANSITION_ALL /* colors, opacity, size and position */
} emp_transition_t;

typedef enum emp_ease {
    EMP_EASE_UNSET = 0,
    EMP_EASE_LINEAR = 801,
    EMP_EASE_IN,
    EMP_EASE_OUT,
    EMP_EASE_IN_OUT
} emp_ease_t;

/* --- The style --- */

/* The values of one block, for example of the hover state. */
typedef struct emp_style_values {
#include <empennage/style_fields.inc>
} emp_style_values_t;

/* The blocks replace each other in this order: base, sm, md, lg, hover, focus, pressed, disabled. A later block
 * replaces only the fields that it sets. But a field for more than one side, such as pad, also replaces the fields for
 * one side of the earlier blocks. */
typedef struct emp_style {
    /* The base values. An app writes the fields directly: .pad = 4. The same values are available as a block with the
     * name base. */
    union {
        emp_style_values_t base;
        struct {
#include <empennage/style_fields.inc>
        };
    };

    /* The window has this logical width or more: 640, 768, 1024. */
    emp_style_values_t sm;
    emp_style_values_t md;
    emp_style_values_t lg;

    emp_style_values_t hover; /* The mouse is over the widget. */
    emp_style_values_t focus; /* The widget has the focus and must show it, as :focus-visible in CSS: the focus came
                               * from the keyboard, or the widget is a text input. */
    emp_style_values_t pressed;
    emp_style_values_t disabled;

    const char *name; /* For log messages and the inspector. It can be NULL. The text must stay valid. */
} emp_style_t;

/* Applies the style to a widget. The widget can be from LVGL or from Empennage.
 * - In each block, a style that the app applies later is stronger. But the order of the blocks comes first, as in
 *   Tailwind CSS: the hover block of an earlier style is stronger than the base block of a later style.
 * - If the widget already has the same style, it becomes the last one.
 * - The function copies the style, and equal styles share one copy. Thus style can be a local variable.
 * - The widget follows the window width, the display scale, the theme and its states without more calls.
 * Returns EMP_ERROR_INVALID_ARGUMENT if a field has a wrong value. The log then names the style and the field, and the
 * widget does not change.
 * Returns EMP_ERROR_LIMIT_REACHED if this part of the widget has EMP_STYLES_MAX styles. The styles of a component count
 * also. A style that the widget already has needs no new place. */
emp_result_t emp_style_apply(lv_obj_t *widget, const emp_style_t *style);

/* As emp_style_apply, for one part of an LVGL widget, for example LV_PART_KNOB of a slider. */
emp_result_t emp_style_apply_part(lv_obj_t *widget, lv_part_t part, const emp_style_t *style);

/* Removes a style with equal values from all parts of the widget. Returns EMP_ERROR_INVALID_ARGUMENT if the widget does
 * not have it. */
emp_result_t emp_style_remove(lv_obj_t *widget, const emp_style_t *style);

#ifdef __cplusplus
}
#endif

#endif
