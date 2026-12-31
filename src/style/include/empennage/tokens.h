/* Design tokens: the names that a style uses, and the values that a theme supplies. */

#ifndef EMPENNAGE_TOKENS_H
#define EMPENNAGE_TOKENS_H

#include <empennage/core.h>
#include <empennage/limits.h>
#include <empennage/palette.h>
#include <lvgl.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Each kind of token is a different struct type, and its member has a different name. Thus the compiler rejects a color
 * in a radius field or in a number field. The id numbers start at 1001, so that Empennage finds a plain number in a
 * token field while the program runs. MSVC does not report that mistake.
 *
 * The names are initializers, for example .bg = EMP_BLUE_500. In an expression, write the type first:
 * (emp_color_t)EMP_BLUE_500. */

/* --- Colors --- */

/* A color is a token of the theme, a Tailwind palette color or a fixed color. All three have this type.
 * To make a color partly transparent, set its opacity after it: .bg = EMP_PRIMARY, .bg.opacity = 90
 * For a hover or pressed color, set mix after it: .bg = EMP_PRIMARY, .bg.mix = 15
 * mix is color-mix(in srgb) of CSS with EMP_FOREGROUND, thus the area is darker in a light theme and lighter in a dark
 * theme. It changes the color first, and then opacity applies. A transparent color stays transparent. The color of the
 * text on the area does not change: docs/styles.md describes the effect on the contrast. */
typedef struct emp_color {
    uint16_t color;  /* a value of emp_color_id_t, or a palette color. 0: not set */
    uint8_t opacity; /* percent, 1 to 100. 0: not set, thus 100. For no color, use EMP_TRANSPARENT. */
    uint8_t mix;     /* percent, 0 to 100: the part of EMP_FOREGROUND in the color. Not in a theme. */
    uint32_t rgb;    /* 0xRRGGBB, only for EMP_RGB */
} emp_color_t;

typedef enum emp_color_id {
    EMP_COLOR_ID_TRANSPARENT = 0x2000,
    EMP_COLOR_ID_RGB,
    EMP_COLOR_ID_BLACK,
    EMP_COLOR_ID_WHITE,
    /* The tokens of the theme, in the order of emp_color_tokens_t */
    EMP_COLOR_ID_BACKGROUND = 0x2100,
    EMP_COLOR_ID_FOREGROUND,
    EMP_COLOR_ID_CARD,
    EMP_COLOR_ID_CARD_FOREGROUND,
    EMP_COLOR_ID_POPOVER,
    EMP_COLOR_ID_POPOVER_FOREGROUND,
    EMP_COLOR_ID_PRIMARY,
    EMP_COLOR_ID_PRIMARY_FOREGROUND,
    EMP_COLOR_ID_SECONDARY,
    EMP_COLOR_ID_SECONDARY_FOREGROUND,
    EMP_COLOR_ID_MUTED,
    EMP_COLOR_ID_MUTED_FOREGROUND,
    EMP_COLOR_ID_ACCENT,
    EMP_COLOR_ID_ACCENT_FOREGROUND,
    EMP_COLOR_ID_DANGER,
    EMP_COLOR_ID_DANGER_FOREGROUND,
    EMP_COLOR_ID_BORDER,
    EMP_COLOR_ID_INPUT,
    EMP_COLOR_ID_RING,
    EMP_COLOR_ID_SELECTION,
    EMP_COLOR_ID_OVERLAY
} emp_color_id_t;

/* Forces no color over an earlier style. */
#define EMP_TRANSPARENT {.color = EMP_COLOR_ID_TRANSPARENT}
#define EMP_BLACK {.color = EMP_COLOR_ID_BLACK}
#define EMP_WHITE {.color = EMP_COLOR_ID_WHITE}

/* A fixed color, for example EMP_RGB(0x2B7FFF). Use it in a theme. In a style, it does not change with the theme. */
#define EMP_RGB(value) {.color = EMP_COLOR_ID_RGB, .rgb = (value)}

/* The tokens of the theme. A name with FOREGROUND is the text on the area with the same name. */
#define EMP_BACKGROUND {.color = EMP_COLOR_ID_BACKGROUND}
#define EMP_FOREGROUND {.color = EMP_COLOR_ID_FOREGROUND}
#define EMP_CARD {.color = EMP_COLOR_ID_CARD}
#define EMP_CARD_FOREGROUND {.color = EMP_COLOR_ID_CARD_FOREGROUND}
#define EMP_POPOVER {.color = EMP_COLOR_ID_POPOVER}
#define EMP_POPOVER_FOREGROUND {.color = EMP_COLOR_ID_POPOVER_FOREGROUND}
#define EMP_PRIMARY {.color = EMP_COLOR_ID_PRIMARY}
#define EMP_PRIMARY_FOREGROUND {.color = EMP_COLOR_ID_PRIMARY_FOREGROUND}
#define EMP_SECONDARY {.color = EMP_COLOR_ID_SECONDARY}
#define EMP_SECONDARY_FOREGROUND {.color = EMP_COLOR_ID_SECONDARY_FOREGROUND}
#define EMP_MUTED {.color = EMP_COLOR_ID_MUTED}
#define EMP_MUTED_FOREGROUND {.color = EMP_COLOR_ID_MUTED_FOREGROUND}
#define EMP_ACCENT {.color = EMP_COLOR_ID_ACCENT}
#define EMP_ACCENT_FOREGROUND {.color = EMP_COLOR_ID_ACCENT_FOREGROUND}
#define EMP_DANGER {.color = EMP_COLOR_ID_DANGER}
#define EMP_DANGER_FOREGROUND {.color = EMP_COLOR_ID_DANGER_FOREGROUND}
#define EMP_BORDER {.color = EMP_COLOR_ID_BORDER}
#define EMP_INPUT {.color = EMP_COLOR_ID_INPUT}
#define EMP_RING {.color = EMP_COLOR_ID_RING}
#define EMP_SELECTION {.color = EMP_COLOR_ID_SELECTION}
#define EMP_OVERLAY {.color = EMP_COLOR_ID_OVERLAY}

/* Writes the value of the color in the active theme. Use it to draw with the lv_ functions.
 * Returns EMP_ERROR_INVALID_ARGUMENT if the color is not set or not valid. */
emp_result_t emp_color_resolve(emp_color_t color, lv_color32_t *value);

/* --- Other tokens --- */

/* Corner radius. EMP_RADIUS_NONE forces square corners. EMP_RADIUS_FULL makes the short sides round. */
typedef struct emp_radius {
    uint16_t radius; /* a value of emp_radius_id_t. 0: not set */
} emp_radius_t;

typedef enum emp_radius_id {
    EMP_RADIUS_ID_NONE = 1001,
    EMP_RADIUS_ID_XS,
    EMP_RADIUS_ID_SM,
    EMP_RADIUS_ID_MD,
    EMP_RADIUS_ID_LG,
    EMP_RADIUS_ID_XL,
    EMP_RADIUS_ID_2XL,
    EMP_RADIUS_ID_3XL,
    EMP_RADIUS_ID_4XL,
    EMP_RADIUS_ID_FULL
} emp_radius_id_t;

#define EMP_RADIUS_NONE {.radius = EMP_RADIUS_ID_NONE}
#define EMP_RADIUS_XS {.radius = EMP_RADIUS_ID_XS}
#define EMP_RADIUS_SM {.radius = EMP_RADIUS_ID_SM}
#define EMP_RADIUS_MD {.radius = EMP_RADIUS_ID_MD}
#define EMP_RADIUS_LG {.radius = EMP_RADIUS_ID_LG}
#define EMP_RADIUS_XL {.radius = EMP_RADIUS_ID_XL}
#define EMP_RADIUS_2XL {.radius = EMP_RADIUS_ID_2XL}
#define EMP_RADIUS_3XL {.radius = EMP_RADIUS_ID_3XL}
#define EMP_RADIUS_4XL {.radius = EMP_RADIUS_ID_4XL}
#define EMP_RADIUS_FULL {.radius = EMP_RADIUS_ID_FULL}

/* Shadow. EMP_SHADOW_NONE removes the shadow. */
typedef struct emp_shadow {
    uint16_t shadow; /* a value of emp_shadow_id_t. 0: not set */
} emp_shadow_t;

typedef enum emp_shadow_id {
    EMP_SHADOW_ID_NONE = 1101,
    EMP_SHADOW_ID_2XS,
    EMP_SHADOW_ID_XS,
    EMP_SHADOW_ID_SM,
    EMP_SHADOW_ID_MD,
    EMP_SHADOW_ID_LG,
    EMP_SHADOW_ID_XL,
    EMP_SHADOW_ID_2XL
} emp_shadow_id_t;

#define EMP_SHADOW_NONE {.shadow = EMP_SHADOW_ID_NONE}
#define EMP_SHADOW_2XS {.shadow = EMP_SHADOW_ID_2XS}
#define EMP_SHADOW_XS {.shadow = EMP_SHADOW_ID_XS}
#define EMP_SHADOW_SM {.shadow = EMP_SHADOW_ID_SM}
#define EMP_SHADOW_MD {.shadow = EMP_SHADOW_ID_MD}
#define EMP_SHADOW_LG {.shadow = EMP_SHADOW_ID_LG}
#define EMP_SHADOW_XL {.shadow = EMP_SHADOW_ID_XL}
#define EMP_SHADOW_2XL {.shadow = EMP_SHADOW_ID_2XL}

/* Font size together with its line height. */
typedef struct emp_text_size {
    uint16_t text_size; /* a value of emp_text_size_id_t. 0: not set */
} emp_text_size_t;

typedef enum emp_text_size_id {
    EMP_TEXT_ID_XS = 1201,
    EMP_TEXT_ID_SM,
    EMP_TEXT_ID_BASE,
    EMP_TEXT_ID_LG,
    EMP_TEXT_ID_XL,
    EMP_TEXT_ID_2XL,
    EMP_TEXT_ID_3XL,
    EMP_TEXT_ID_4XL,
    EMP_TEXT_ID_5XL,
    EMP_TEXT_ID_6XL,
    EMP_TEXT_ID_7XL,
    EMP_TEXT_ID_8XL,
    EMP_TEXT_ID_9XL
} emp_text_size_id_t;

#define EMP_TEXT_XS {.text_size = EMP_TEXT_ID_XS}
#define EMP_TEXT_SM {.text_size = EMP_TEXT_ID_SM}
#define EMP_TEXT_BASE {.text_size = EMP_TEXT_ID_BASE}
#define EMP_TEXT_LG {.text_size = EMP_TEXT_ID_LG}
#define EMP_TEXT_XL {.text_size = EMP_TEXT_ID_XL}
#define EMP_TEXT_2XL {.text_size = EMP_TEXT_ID_2XL}
#define EMP_TEXT_3XL {.text_size = EMP_TEXT_ID_3XL}
#define EMP_TEXT_4XL {.text_size = EMP_TEXT_ID_4XL}
#define EMP_TEXT_5XL {.text_size = EMP_TEXT_ID_5XL}
#define EMP_TEXT_6XL {.text_size = EMP_TEXT_ID_6XL}
#define EMP_TEXT_7XL {.text_size = EMP_TEXT_ID_7XL}
#define EMP_TEXT_8XL {.text_size = EMP_TEXT_ID_8XL}
#define EMP_TEXT_9XL {.text_size = EMP_TEXT_ID_9XL}

/* Font weight, from 100 (THIN) to 900 (BLACK) in steps of 100. */
typedef struct emp_weight {
    uint16_t weight; /* a value of emp_weight_id_t. 0: not set */
} emp_weight_t;

typedef enum emp_weight_id {
    EMP_WEIGHT_ID_THIN = 1301,
    EMP_WEIGHT_ID_EXTRALIGHT,
    EMP_WEIGHT_ID_LIGHT,
    EMP_WEIGHT_ID_NORMAL,
    EMP_WEIGHT_ID_MEDIUM,
    EMP_WEIGHT_ID_SEMIBOLD,
    EMP_WEIGHT_ID_BOLD,
    EMP_WEIGHT_ID_EXTRABOLD,
    EMP_WEIGHT_ID_BLACK
} emp_weight_id_t;

#define EMP_WEIGHT_THIN {.weight = EMP_WEIGHT_ID_THIN}
#define EMP_WEIGHT_EXTRALIGHT {.weight = EMP_WEIGHT_ID_EXTRALIGHT}
#define EMP_WEIGHT_LIGHT {.weight = EMP_WEIGHT_ID_LIGHT}
#define EMP_WEIGHT_NORMAL {.weight = EMP_WEIGHT_ID_NORMAL}
#define EMP_WEIGHT_MEDIUM {.weight = EMP_WEIGHT_ID_MEDIUM}
#define EMP_WEIGHT_SEMIBOLD {.weight = EMP_WEIGHT_ID_SEMIBOLD}
#define EMP_WEIGHT_BOLD {.weight = EMP_WEIGHT_ID_BOLD}
#define EMP_WEIGHT_EXTRABOLD {.weight = EMP_WEIGHT_ID_EXTRABOLD}
#define EMP_WEIGHT_BLACK {.weight = EMP_WEIGHT_ID_BLACK}

/* Line height as a factor of the font size: 1, 1.25, 1.375, 1.5, 1.625 and 2. It replaces the line height of the
 * text size. */
typedef struct emp_leading {
    uint16_t leading; /* a value of emp_leading_id_t. 0: not set */
} emp_leading_t;

typedef enum emp_leading_id {
    EMP_LEADING_ID_NONE = 1401,
    EMP_LEADING_ID_TIGHT,
    EMP_LEADING_ID_SNUG,
    EMP_LEADING_ID_NORMAL,
    EMP_LEADING_ID_RELAXED,
    EMP_LEADING_ID_LOOSE
} emp_leading_id_t;

#define EMP_LEADING_NONE {.leading = EMP_LEADING_ID_NONE}
#define EMP_LEADING_TIGHT {.leading = EMP_LEADING_ID_TIGHT}
#define EMP_LEADING_SNUG {.leading = EMP_LEADING_ID_SNUG}
#define EMP_LEADING_NORMAL {.leading = EMP_LEADING_ID_NORMAL}
#define EMP_LEADING_RELAXED {.leading = EMP_LEADING_ID_RELAXED}
#define EMP_LEADING_LOOSE {.leading = EMP_LEADING_ID_LOOSE}

/* Space between letters as a factor of the font size: -0.05, -0.025, 0, 0.025, 0.05 and 0.1. */
typedef struct emp_tracking {
    uint16_t tracking; /* a value of emp_tracking_id_t. 0: not set */
} emp_tracking_t;

typedef enum emp_tracking_id {
    EMP_TRACKING_ID_TIGHTER = 1501,
    EMP_TRACKING_ID_TIGHT,
    EMP_TRACKING_ID_NORMAL,
    EMP_TRACKING_ID_WIDE,
    EMP_TRACKING_ID_WIDER,
    EMP_TRACKING_ID_WIDEST
} emp_tracking_id_t;

#define EMP_TRACKING_TIGHTER {.tracking = EMP_TRACKING_ID_TIGHTER}
#define EMP_TRACKING_TIGHT {.tracking = EMP_TRACKING_ID_TIGHT}
#define EMP_TRACKING_NORMAL {.tracking = EMP_TRACKING_ID_NORMAL}
#define EMP_TRACKING_WIDE {.tracking = EMP_TRACKING_ID_WIDE}
#define EMP_TRACKING_WIDER {.tracking = EMP_TRACKING_ID_WIDER}
#define EMP_TRACKING_WIDEST {.tracking = EMP_TRACKING_ID_WIDEST}

/* Font family. The theme supplies the family name. */
typedef struct emp_font {
    uint16_t font; /* a value of emp_font_id_t. 0: not set */
} emp_font_t;

typedef enum emp_font_id {
    EMP_FONT_ID_SANS = 1601,
    EMP_FONT_ID_SERIF,
    EMP_FONT_ID_MONO
} emp_font_id_t;

#define EMP_FONT_SANS {.font = EMP_FONT_ID_SANS}
#define EMP_FONT_SERIF {.font = EMP_FONT_ID_SERIF}
#define EMP_FONT_MONO {.font = EMP_FONT_ID_MONO}

/* Blur radius: 0, 4, 8, 12, 16, 24, 40 and 64 logical pixels. */
typedef struct emp_blur {
    uint16_t blur; /* a value of emp_blur_id_t. 0: not set */
} emp_blur_t;

typedef enum emp_blur_id {
    EMP_BLUR_ID_NONE = 1701,
    EMP_BLUR_ID_XS,
    EMP_BLUR_ID_SM,
    EMP_BLUR_ID_MD,
    EMP_BLUR_ID_LG,
    EMP_BLUR_ID_XL,
    EMP_BLUR_ID_2XL,
    EMP_BLUR_ID_3XL
} emp_blur_id_t;

#define EMP_BLUR_NONE {.blur = EMP_BLUR_ID_NONE}
#define EMP_BLUR_XS {.blur = EMP_BLUR_ID_XS}
#define EMP_BLUR_SM {.blur = EMP_BLUR_ID_SM}
#define EMP_BLUR_MD {.blur = EMP_BLUR_ID_MD}
#define EMP_BLUR_LG {.blur = EMP_BLUR_ID_LG}
#define EMP_BLUR_XL {.blur = EMP_BLUR_ID_XL}
#define EMP_BLUR_2XL {.blur = EMP_BLUR_ID_2XL}
#define EMP_BLUR_3XL {.blur = EMP_BLUR_ID_3XL}

/* --- Values of the tokens --- */

/* A theme contains one emp_tokens_t. A value of 0 is not set, and EMP_ZERO (style.h) forces 0. Lengths are in logical
 * pixels. */

/* A color here is a palette color or a fixed color, but not a token of the theme. */
typedef struct emp_color_tokens {
    emp_color_t background; /* the window */
    emp_color_t foreground; /* text on the window */
    emp_color_t card; /* an area on the window */
    emp_color_t card_foreground;
    emp_color_t popover; /* an area above the UI, such as a dialog or an open list */
    emp_color_t popover_foreground;
    emp_color_t primary; /* the main action */
    emp_color_t primary_foreground;
    emp_color_t secondary; /* other actions */
    emp_color_t secondary_foreground;
    emp_color_t muted; /* a quiet area */
    emp_color_t muted_foreground; /* less important text, also on the window */
    emp_color_t accent; /* the item under the mouse */
    emp_color_t accent_foreground;
    emp_color_t danger; /* an action that destroys data, and errors */
    emp_color_t danger_foreground;
    emp_color_t border; /* lines between areas */
    emp_color_t input; /* the border of an input component */
    emp_color_t ring; /* the focus ring */
    emp_color_t selection; /* selected text */
    emp_color_t overlay; /* the layer between a dialog and the UI */
} emp_color_tokens_t;

typedef struct emp_radius_tokens {
    float xs, sm, md, lg, xl, xl2, xl3, xl4;
} emp_radius_tokens_t;

typedef struct emp_text_metrics {
    float size;
    float line_height;
} emp_text_metrics_t;

typedef struct emp_text_tokens {
    emp_text_metrics_t xs, sm, base, lg, xl, xl2, xl3, xl4, xl5, xl6, xl7, xl8, xl9;
} emp_text_tokens_t;

/* LVGL draws one shadow for each widget. */
typedef struct emp_shadow_values {
    float offset_x;
    float offset_y;
    float blur;
    float spread;
    float opacity; /* percent */
} emp_shadow_values_t;

typedef struct emp_shadow_tokens {
    emp_shadow_values_t xs2, xs, sm, md, lg, xl, xl2;
} emp_shadow_tokens_t;

/* Family names. "Inter" is always available, except with the CMake option EMP_FONT=none. For other names, see font.h. */
typedef struct emp_font_tokens {
    char sans[EMP_FONT_FAMILY_MAX];
    char serif[EMP_FONT_FAMILY_MAX];
    char mono[EMP_FONT_FAMILY_MAX];
} emp_font_tokens_t;

typedef struct emp_tokens {
    emp_color_tokens_t color;
    float spacing; /* one spacing step */
    emp_radius_tokens_t radius;
    emp_text_tokens_t text;
    emp_shadow_tokens_t shadow;
    emp_font_tokens_t font;
} emp_tokens_t;

#ifdef __cplusplus
}
#endif

#endif
