/* Values as text for the inspector and the MCP server, and the names in the opposite direction. The names are those that
 * an app writes in its styles. */

#include "style_private.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* --- Names --- */

/* The names of numbers that follow each other */
typedef struct names {
    emp_value_kind_t kind;
    const char *prefix;
    uint32_t first;
    size_t count;
    const char *const *list;
} names_t;

static const char *const radius_names[] = {"NONE", "XS", "SM", "MD", "LG", "XL", "2XL", "3XL", "4XL", "FULL"};
static const char *const shadow_names[] = {"NONE", "2XS", "XS", "SM", "MD", "LG", "XL", "2XL"};
static const char *const text_size_names[] = {"XS",  "SM",  "BASE", "LG",  "XL",  "2XL", "3XL",
                                              "4XL", "5XL", "6XL",  "7XL", "8XL", "9XL"};
static const char *const weight_names[] = {"THIN",     "EXTRALIGHT", "LIGHT",     "NORMAL", "MEDIUM",
                                           "SEMIBOLD", "BOLD",       "EXTRABOLD", "BLACK"};
static const char *const leading_names[] = {"NONE", "TIGHT", "SNUG", "NORMAL", "RELAXED", "LOOSE"};
static const char *const tracking_names[] = {"TIGHTER", "TIGHT", "NORMAL", "WIDE", "WIDER", "WIDEST"};
static const char *const font_names[] = {"SANS", "SERIF", "MONO"};
static const char *const blur_names[] = {"NONE", "XS", "SM", "MD", "LG", "XL", "2XL", "3XL"};
static const char *const flow_names[] = {"FLOW_NONE", "ROW",         "ROW_WRAP",       "ROW_REVERSE",
                                         "COLUMN",    "COLUMN_WRAP", "COLUMN_REVERSE", "GRID"};
static const char *const align_names[] = {"START", "CENTER", "END", "STRETCH", "BETWEEN", "AROUND", "EVENLY"};
static const char *const text_align_names[] = {"LEFT", "CENTER", "RIGHT"};
static const char *const decoration_names[] = {"NO_UNDERLINE", "UNDERLINE", "LINE_THROUGH"};
static const char *const gradient_names[] = {"NONE", "TO_RIGHT", "TO_LEFT", "TO_BOTTOM", "TO_TOP"};
static const char *const clip_names[] = {"SQUARE", "ROUNDED"};
static const char *const transition_names[] = {"NONE", "COLORS", "OPACITY", "ALL"};
static const char *const ease_names[] = {"LINEAR", "IN", "OUT", "IN_OUT"};

/* The names of LVGL */
static const char *const lvgl_layout_names[] = {"none", "flex", "grid"};
static const char *const lvgl_flex_align_names[] = {"start", "end", "center", "evenly", "around", "between"};
static const char *const lvgl_grid_align_names[] = {"start", "center", "end", "stretch", "evenly", "around", "between"};
static const char *const lvgl_gradient_names[] = {"none", "vertical", "horizontal", "linear", "radial", "conical"};
static const char *const lvgl_text_align_names[] = {"auto", "left", "center", "right"};
static const char *const lvgl_decoration_names[] = {"none", "underline", "line through", "underline and line through"};
static const char *const lvgl_clip_names[] = {"square", "rounded"};

#define NAMES(list) sizeof(list) / sizeof((list)[0]), (list)

/* Tokens. The field is a struct with one uint16_t. */
static const names_t token_names[] = {
    {EMP_VALUE_RADIUS, "EMP_RADIUS_", EMP_RADIUS_ID_NONE, NAMES(radius_names)},
    {EMP_VALUE_SHADOW, "EMP_SHADOW_", EMP_SHADOW_ID_NONE, NAMES(shadow_names)},
    {EMP_VALUE_TEXT_SIZE, "EMP_TEXT_", EMP_TEXT_ID_XS, NAMES(text_size_names)},
    {EMP_VALUE_TEXT_SIZE_NAME, "EMP_TEXT_", EMP_TEXT_ID_XS, NAMES(text_size_names)},
    {EMP_VALUE_WEIGHT, "EMP_WEIGHT_", EMP_WEIGHT_ID_THIN, NAMES(weight_names)},
    {EMP_VALUE_LEADING, "EMP_LEADING_", EMP_LEADING_ID_NONE, NAMES(leading_names)},
    {EMP_VALUE_TRACKING, "EMP_TRACKING_", EMP_TRACKING_ID_TIGHTER, NAMES(tracking_names)},
    {EMP_VALUE_FONT, "EMP_FONT_", EMP_FONT_ID_SANS, NAMES(font_names)},
    {EMP_VALUE_BLUR, "EMP_BLUR_", EMP_BLUR_ID_NONE, NAMES(blur_names)},
};

/* Keywords. The field is an enum. */
static const names_t keyword_names[] = {
    {EMP_VALUE_FLOW, "EMP_", EMP_FLOW_NONE, NAMES(flow_names)},
    {EMP_VALUE_FLEX_ALIGN, "EMP_", EMP_START, NAMES(align_names)},
    {EMP_VALUE_GRID_ALIGN, "EMP_", EMP_START, NAMES(align_names)},
    {EMP_VALUE_GRADIENT, "EMP_GRADIENT_", EMP_GRADIENT_NONE, NAMES(gradient_names)},
    {EMP_VALUE_CLIP, "EMP_CLIP_", EMP_CLIP_SQUARE, NAMES(clip_names)},
    {EMP_VALUE_TEXT_ALIGN, "EMP_TEXT_", EMP_TEXT_LEFT, NAMES(text_align_names)},
    {EMP_VALUE_DECORATION, "EMP_", EMP_NO_UNDERLINE, NAMES(decoration_names)},
    {EMP_VALUE_TRANSITION, "EMP_TRANSITION_", EMP_TRANSITION_NONE, NAMES(transition_names)},
    {EMP_VALUE_EASE, "EMP_EASE_", EMP_EASE_LINEAR, NAMES(ease_names)},
};

static const names_t lvgl_names[] = {
    {EMP_VALUE_FLOW, "", LV_LAYOUT_NONE, NAMES(lvgl_layout_names)},
    {EMP_VALUE_FLEX_ALIGN, "", LV_FLEX_ALIGN_START, NAMES(lvgl_flex_align_names)},
    {EMP_VALUE_GRID_ALIGN, "", LV_GRID_ALIGN_START, NAMES(lvgl_grid_align_names)},
    {EMP_VALUE_GRADIENT, "", LV_GRAD_DIR_NONE, NAMES(lvgl_gradient_names)},
    {EMP_VALUE_CLIP, "", 0, NAMES(lvgl_clip_names)},
    {EMP_VALUE_TEXT_ALIGN, "", LV_TEXT_ALIGN_AUTO, NAMES(lvgl_text_align_names)},
    {EMP_VALUE_DECORATION, "", LV_TEXT_DECOR_NONE, NAMES(lvgl_decoration_names)},
};

/* Returns false if the table has no entry for the kind. */
static bool write_name(const names_t *table, size_t table_size, emp_value_kind_t kind, uint32_t number, char *text,
                       size_t size)
{
    for (size_t i = 0; i < table_size; i++) {
        const names_t *names = &table[i];
        if (names->kind != kind) {
            continue;
        }
        if (number >= names->first && number - names->first < names->count) {
            (void)snprintf(text, size, "%s%s", names->prefix, names->list[number - names->first]);
        } else {
            (void)snprintf(text, size, "%u", (unsigned int)number);
        }
        return true;
    }
    return false;
}

static uint32_t find_in(const names_t *table, size_t table_size, const char *name, uint32_t first, uint32_t last)
{
    for (size_t i = 0; i < table_size; i++) {
        const names_t *names = &table[i];
        const size_t prefix = strlen(names->prefix);
        const bool is_possible = names->first >= first && names->first <= last && strncmp(name, names->prefix, prefix) == 0;
        for (uint32_t j = 0; is_possible && j < names->count && names->first + j <= last; j++) {
            if (strcmp(name + prefix, names->list[j]) == 0) {
                return names->first + j;
            }
        }
    }
    return 0;
}

uint32_t emp_find_name(const char *name, uint32_t first, uint32_t last)
{
    const uint32_t token = find_in(token_names, sizeof(token_names) / sizeof(token_names[0]), name, first, last);
    return token != 0U ? token
                       : find_in(keyword_names, sizeof(keyword_names) / sizeof(keyword_names[0]), name, first, last);
}

bool emp_token_name(uint32_t token, char *text, size_t size)
{
    for (size_t i = 0; i < sizeof(token_names) / sizeof(token_names[0]); i++) {
        const names_t *names = &token_names[i];
        if (token >= names->first && token - names->first < names->count) {
            return write_name(names, 1, names->kind, token, text, size);
        }
    }
    return false;
}

/* --- Colors --- */

static const char *const family_names[] = {
    "RED",  "ORANGE", "AMBER",  "YELLOW", "LIME",    "GREEN", "EMERALD", "TEAL",  "CYAN",
    "SKY",  "BLUE",   "INDIGO", "VIOLET", "PURPLE",  "FUCHSIA", "PINK",  "ROSE",  "SLATE",
    "GRAY", "ZINC",   "NEUTRAL", "STONE", "MAUVE",   "OLIVE", "MIST",    "TAUPE",
};

/* From EMP_COLOR_ID_BACKGROUND */
static const char *const color_names[] = {
    "BACKGROUND", "FOREGROUND",           "CARD",  "CARD_FOREGROUND",  "POPOVER", "POPOVER_FOREGROUND",
    "PRIMARY",    "PRIMARY_FOREGROUND",   "SECONDARY", "SECONDARY_FOREGROUND", "MUTED", "MUTED_FOREGROUND",
    "ACCENT",     "ACCENT_FOREGROUND",    "DANGER", "DANGER_FOREGROUND", "BORDER", "INPUT",
    "RING",       "SELECTION",            "OVERLAY",
};

_Static_assert(sizeof(color_names) / sizeof(color_names[0]) == EMP_COLOR_ID_OVERLAY - EMP_COLOR_ID_BACKGROUND + 1,
               "Each color of the theme has a name.");
_Static_assert(sizeof(family_names) / sizeof(family_names[0]) ==
                   (EMP_PALETTE_TAUPE - EMP_PALETTE_RED) / (EMP_PALETTE_ORANGE - EMP_PALETTE_RED) + 1,
               "Each family of the palette has a name.");

static void write_palette_name(uint32_t color, char *text, size_t size)
{
    static const unsigned int shades[] = {50, 100, 200, 300, 400, 500, 600, 700, 800, 900, 950};
    const uint32_t step = EMP_PALETTE_ORANGE - EMP_PALETTE_RED;
    const uint32_t family = (color - EMP_PALETTE_RED) / step;
    const uint32_t shade = (color - EMP_PALETTE_RED) % step;
    if (color >= EMP_PALETTE_RED && family < sizeof(family_names) / sizeof(family_names[0]) &&
        shade < sizeof(shades) / sizeof(shades[0])) {
        (void)snprintf(text, size, "EMP_%s_%u", family_names[family], shades[shade]);
    }
}

static void write_color_id(emp_color_t color, char *text, size_t size)
{
    switch (color.color) {
    case EMP_COLOR_ID_TRANSPARENT:
        (void)snprintf(text, size, "EMP_TRANSPARENT");
        return;
    case EMP_COLOR_ID_RGB:
        (void)snprintf(text, size, "EMP_RGB");
        return;
    case EMP_COLOR_ID_BLACK:
        (void)snprintf(text, size, "EMP_BLACK");
        return;
    case EMP_COLOR_ID_WHITE:
        (void)snprintf(text, size, "EMP_WHITE");
        return;
    default:
        break;
    }
    if (color.color >= EMP_COLOR_ID_BACKGROUND && color.color <= EMP_COLOR_ID_OVERLAY) {
        (void)snprintf(text, size, "EMP_%s", color_names[color.color - EMP_COLOR_ID_BACKGROUND]);
    } else {
        write_palette_name(color.color, text, size);
    }
}

void emp_color_name(emp_color_t color, char *text, size_t size)
{
    text[0] = '\0';
    write_color_id(color, text, size);
}

/* Returns true if a color in this range has the name. */
static bool find_color_in(const char *name, uint32_t first, uint32_t last, emp_color_t *color)
{
    for (uint32_t id = first; id <= last; id++) {
        char text[40];
        *color = (emp_color_t){.color = (uint16_t)id};
        emp_color_name(*color, text, sizeof(text));
        if (strcmp(text, name) == 0) {
            return true;
        }
    }
    *color = (emp_color_t){0};
    return false;
}

bool emp_find_color(const char *name, emp_color_t *color)
{
    return name[0] != '\0' && strcmp(name, "EMP_RGB") != 0 &&
           (find_color_in(name, EMP_COLOR_ID_TRANSPARENT, EMP_COLOR_ID_WHITE, color) ||
            find_color_in(name, EMP_COLOR_ID_BACKGROUND, EMP_COLOR_ID_OVERLAY, color) ||
            find_color_in(name, EMP_PALETTE_RED, EMP_PALETTE_TAUPE + 10U, color));
}

/* The opacity is a part of the LVGL value, thus the name does not contain it. */
static void write_color_name(emp_color_t color, char *text, size_t size)
{
    write_color_id(color, text, size);
    if (color.mix != 0U) {
        const size_t length = strlen(text);
        (void)snprintf(text + length, size - length, ", mix %u %%", (unsigned int)color.mix);
    }
}

/* --- Fields --- */

static const void *place_of(const emp_style_values_t *values, size_t offset)
{
    return (const unsigned char *)values + offset;
}

static float read_number(const emp_style_values_t *values, size_t offset, size_t index)
{
    float number = 0.0f;
    (void)memcpy(&number, (const unsigned char *)place_of(values, offset) + index * sizeof(number), sizeof(number));
    return number;
}

static void write_length(float length, char *text, size_t size)
{
    if (length == EMP_FULL) {
        (void)snprintf(text, size, "EMP_FULL");
    } else if (length == EMP_FIT) {
        (void)snprintf(text, size, "EMP_FIT");
    } else if (length > EMP_FR(0)) {
        (void)snprintf(text, size, "EMP_FR(%d)", (int)lroundf(length - EMP_FR(0)));
    } else if (length > EMP_FRACTION(0, 1)) {
        (void)snprintf(text, size, "EMP_FRACTION");
    } else {
        const float steps = emp_number(length);
        (void)snprintf(text, size, "%.4g %s", (double)steps, steps == 1.0f ? "step" : "steps");
    }
}

static void write_tracks(const emp_style_values_t *values, size_t offset, char *text, size_t size)
{
    size_t length = 0;
    for (size_t i = 0; i < EMP_TRACKS_MAX && length < size; i++) {
        const float track = read_number(values, offset, i);
        if (track == 0.0f) {
            return;
        }
        char name[32];
        write_length(track, name, sizeof(name));
        (void)snprintf(text + length, size - length, "%s%s", i > 0U ? ", " : "", name);
        length = strlen(text);
    }
}

static bool write_token(emp_value_kind_t kind, const emp_style_values_t *values, size_t offset, char *text, size_t size)
{
    uint16_t token = 0;
    (void)memcpy(&token, place_of(values, offset), sizeof(token));
    if (!write_name(token_names, sizeof(token_names) / sizeof(token_names[0]), kind, token, text, size)) {
        return false;
    }
    const size_t length = strlen(text);
    if (kind == EMP_VALUE_TEXT_SIZE) {
        const emp_text_metrics_t metrics = emp_token_text_size((emp_text_size_t){.text_size = token});
        (void)snprintf(text + length, size - length, ", %.4g px", (double)metrics.size);
    } else if (kind == EMP_VALUE_WEIGHT) {
        (void)snprintf(text + length, size - length, ", %u", (token - EMP_WEIGHT_ID_THIN + 1U) * 100U);
    } else if (kind == EMP_VALUE_FONT) {
        (void)snprintf(text + length, size - length, ", %s", emp_token_font((emp_font_t){.font = token}));
    }
    return true;
}

static void write_keyword(emp_value_kind_t kind, const emp_style_values_t *values, size_t offset, char *text,
                          size_t size)
{
    uint32_t keyword = 0;
    (void)memcpy(&keyword, place_of(values, offset), sizeof(keyword));
    (void)write_name(keyword_names, sizeof(keyword_names) / sizeof(keyword_names[0]), kind, keyword, text, size);
}

void emp_write_field_text(emp_value_kind_t kind, const emp_style_values_t *values, size_t offset, char *text,
                          size_t size)
{
    text[0] = '\0';
    switch (kind) {
    case EMP_VALUE_STEPS:
    case EMP_VALUE_LENGTH:
        write_length(read_number(values, offset, 0), text, size);
        break;
    case EMP_VALUE_TRACKS:
        write_tracks(values, offset, text, size);
        break;
    case EMP_VALUE_MILLISECONDS:
        (void)snprintf(text, size, "%.4g ms", (double)emp_number(read_number(values, offset, 0)));
        break;
    case EMP_VALUE_COLOR: {
        emp_color_t color = {0};
        (void)memcpy(&color, place_of(values, offset), sizeof(color));
        write_color_name(color, text, size);
        break;
    }
    default:
        if (!write_token(kind, values, offset, text, size)) {
            write_keyword(kind, values, offset, text, size);
        }
        break;
    }
}

/* --- Values of LVGL --- */

static void write_pixels(float display_pixels, float scale, char *text, size_t size)
{
    (void)snprintf(text, size, "%.4g px", (double)(display_pixels / scale));
}

static void write_lvgl_length(int32_t length, float scale, char *text, size_t size)
{
    if (length == LV_SIZE_CONTENT) {
        (void)snprintf(text, size, "size of the content");
    } else if (LV_COORD_IS_PCT(length)) {
        (void)snprintf(text, size, "%d %%", (int)LV_COORD_GET_PCT(length));
    } else {
        write_pixels((float)length, scale, text, size);
    }
}

static void write_lvgl_tracks(const int32_t *tracks, float scale, char *text, size_t size)
{
    size_t length = 0;
    for (size_t i = 0; tracks != NULL && tracks[i] != LV_GRID_TEMPLATE_LAST && length < size; i++) {
        char track[32];
        if (tracks[i] == LV_GRID_CONTENT) {
            (void)snprintf(track, sizeof(track), "content");
        } else if (tracks[i] > LV_GRID_FR(0)) {
            (void)snprintf(track, sizeof(track), "%dfr", (int)(tracks[i] - LV_GRID_FR(0)));
        } else {
            write_pixels((float)tracks[i], scale, track, sizeof(track));
        }
        (void)snprintf(text + length, size - length, "%s%s", i > 0U ? ", " : "", track);
        length = strlen(text);
    }
}

static void write_sides(int32_t sides, char *text, size_t size)
{
    const unsigned int flags = (unsigned int)sides;
    if ((flags & LV_BORDER_SIDE_FULL) == LV_BORDER_SIDE_FULL) {
        (void)snprintf(text, size, "all sides");
        return;
    }
    (void)snprintf(text, size, "%s%s%s%s%s", (flags & LV_BORDER_SIDE_FULL) == 0U ? "none " : "",
                   (flags & LV_BORDER_SIDE_TOP) != 0U ? "top " : "", (flags & LV_BORDER_SIDE_RIGHT) != 0U ? "right " : "",
                   (flags & LV_BORDER_SIDE_BOTTOM) != 0U ? "bottom " : "",
                   (flags & LV_BORDER_SIDE_LEFT) != 0U ? "left " : "");
    text[strlen(text) - 1U] = '\0'; /* the last space */
}

static unsigned int percent_of(lv_opa_t opacity)
{
    return (opacity * 100U + LV_OPA_COVER / 2U) / LV_OPA_COVER;
}

static void write_lvgl_color(lv_color_t color, lv_opa_t opacity, char *text, size_t size)
{
    if (opacity == LV_OPA_COVER) {
        (void)snprintf(text, size, "#%02X%02X%02X", color.red, color.green, color.blue);
    } else {
        (void)snprintf(text, size, "#%02X%02X%02X, %u %%", color.red, color.green, color.blue, percent_of(opacity));
    }
}

void emp_write_lvgl_text(emp_value_kind_t kind, lv_style_value_t value, lv_opa_t opacity, float scale, char *text,
                         size_t size)
{
    text[0] = '\0';
    switch (kind) {
    case EMP_VALUE_STEPS:
    case EMP_VALUE_PIXELS:
        write_pixels((float)value.num, scale, text, size);
        break;
    case EMP_VALUE_LENGTH:
        write_lvgl_length(value.num, scale, text, size);
        break;
    case EMP_VALUE_TRACKS:
        write_lvgl_tracks(value.ptr, scale, text, size);
        break;
    case EMP_VALUE_COUNT:
        (void)snprintf(text, size, "%d", (int)value.num);
        break;
    case EMP_VALUE_OPACITY:
        (void)snprintf(text, size, "%u %%", percent_of((lv_opa_t)value.num));
        break;
    case EMP_VALUE_SIDES:
        write_sides(value.num, text, size);
        break;
    case EMP_VALUE_BLUR_WIDTH:
        (void)snprintf(text, size, "blur %.4g px", (double)((float)value.num / 2.0f / scale));
        break;
    case EMP_VALUE_FONT_HEIGHT:
        (void)snprintf(text, size, "line height %.4g px",
                       (double)((float)lv_font_get_line_height(value.ptr) / scale));
        break;
    case EMP_VALUE_COLOR:
        write_lvgl_color(value.color, opacity, text, size);
        break;
    case EMP_VALUE_RADIUS:
        if (value.num == LV_RADIUS_CIRCLE) {
            (void)snprintf(text, size, "circle");
        } else {
            write_lvgl_length(value.num, scale, text, size);
        }
        break;
    default:
        (void)write_name(lvgl_names, sizeof(lvgl_names) / sizeof(lvgl_names[0]), kind, (uint32_t)value.num, text, size);
        break;
    }
}
