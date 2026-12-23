/* The table of all style fields: the check of the values, the copy and the merge rule use it. */

#include "style_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>

#include <math.h>
#include <string.h>

typedef enum field_kind {
    KIND_NUMBER,     /* 0 or more */
    KIND_ANY_NUMBER, /* also negative */
    KIND_COUNT,      /* a whole number from 1 to EMP_TRACKS_MAX */
    KIND_PERCENT,    /* 0 to 100 */
    KIND_SIZE,       /* 0 or more, EMP_FULL, EMP_FRACTION or EMP_FIT */
    KIND_TRACKS,     /* an array of tracks */
    KIND_COLOR,
    KIND_TOKEN,      /* a struct with one uint16_t */
    KIND_KEYWORD     /* an enum */
} field_kind_t;

typedef struct field {
    const char *name;
    size_t offset;
    size_t size;
    field_kind_t kind;
    uint32_t first;   /* KIND_TOKEN: the smallest number */
    uint32_t last;    /* KIND_TOKEN: the largest number. KIND_KEYWORD: one bit for each permitted value. */
    const char *hint; /* KIND_TOKEN and KIND_KEYWORD: what the field accepts */
} field_t;

#define FIELD(field_name) \
    .name = #field_name, .offset = offsetof(emp_style_values_t, field_name), \
    .size = sizeof(((emp_style_values_t *)0)->field_name)
#define BIT(value) (1U << (value))

enum {
    ALIGN_CENTER = BIT(EMP_START) | BIT(EMP_CENTER) | BIT(EMP_END),
    ALIGN_CELL = ALIGN_CENTER | BIT(EMP_STRETCH),
    ALIGN_CONTENT = ALIGN_CENTER | BIT(EMP_BETWEEN) | BIT(EMP_AROUND) | BIT(EMP_EVENLY)
};

/* In the order of style_fields.inc */
static const field_t fields[] = {
    {FIELD(flow), KIND_KEYWORD, .last = BIT(EMP_GRID + 1) - 2U, .hint = "a value of emp_flow_t"},
    {FIELD(justify), KIND_KEYWORD, .last = ALIGN_CONTENT, .hint = "a value of emp_align_t, but not EMP_STRETCH"},
    {FIELD(items), KIND_KEYWORD, .last = ALIGN_CENTER, .hint = "EMP_START, EMP_CENTER or EMP_END"},
    {FIELD(content), KIND_KEYWORD, .last = ALIGN_CONTENT, .hint = "a value of emp_align_t, but not EMP_STRETCH"},
    {FIELD(gap), KIND_NUMBER},
    {FIELD(gap_x), KIND_NUMBER},
    {FIELD(gap_y), KIND_NUMBER},
    {FIELD(cols), KIND_COUNT},
    {FIELD(rows), KIND_COUNT},
    {FIELD(col_tracks), KIND_TRACKS},
    {FIELD(row_tracks), KIND_TRACKS},

    {FIELD(grow), KIND_NUMBER},
    {FIELD(col_start), KIND_COUNT},
    {FIELD(row_start), KIND_COUNT},
    {FIELD(col_span), KIND_COUNT},
    {FIELD(row_span), KIND_COUNT},
    {FIELD(justify_self), KIND_KEYWORD, .last = ALIGN_CELL, .hint = "EMP_START, EMP_CENTER, EMP_END or EMP_STRETCH"},
    {FIELD(self), KIND_KEYWORD, .last = ALIGN_CELL, .hint = "EMP_START, EMP_CENTER, EMP_END or EMP_STRETCH"},
    {FIELD(left), KIND_ANY_NUMBER},
    {FIELD(top), KIND_ANY_NUMBER},
    {FIELD(translate_x), KIND_ANY_NUMBER},
    {FIELD(translate_y), KIND_ANY_NUMBER},

    {FIELD(w), KIND_SIZE},
    {FIELD(h), KIND_SIZE},
    {FIELD(min_w), KIND_SIZE},
    {FIELD(min_h), KIND_SIZE},
    {FIELD(max_w), KIND_SIZE},
    {FIELD(max_h), KIND_SIZE},

    {FIELD(pad), KIND_NUMBER},
    {FIELD(pad_x), KIND_NUMBER},
    {FIELD(pad_y), KIND_NUMBER},
    {FIELD(pad_t), KIND_NUMBER},
    {FIELD(pad_r), KIND_NUMBER},
    {FIELD(pad_b), KIND_NUMBER},
    {FIELD(pad_l), KIND_NUMBER},
    {FIELD(margin), KIND_ANY_NUMBER},
    {FIELD(margin_x), KIND_ANY_NUMBER},
    {FIELD(margin_y), KIND_ANY_NUMBER},
    {FIELD(margin_t), KIND_ANY_NUMBER},
    {FIELD(margin_r), KIND_ANY_NUMBER},
    {FIELD(margin_b), KIND_ANY_NUMBER},
    {FIELD(margin_l), KIND_ANY_NUMBER},

    {FIELD(bg), KIND_COLOR},
    {FIELD(gradient), KIND_KEYWORD, .last = BIT(EMP_GRADIENT_TO_TOP + 1) - 2U, .hint = "a value of emp_gradient_t"},
    {FIELD(from), KIND_COLOR},
    {FIELD(to), KIND_COLOR},
    {FIELD(radius), KIND_TOKEN, EMP_RADIUS_ID_NONE, EMP_RADIUS_ID_FULL, "a radius such as EMP_RADIUS_MD"},
    {FIELD(clip), KIND_KEYWORD, .last = BIT(EMP_CLIP_ROUNDED + 1) - 2U, .hint = "a value of emp_clip_t"},
    {FIELD(border), KIND_NUMBER},
    {FIELD(border_sides), KIND_KEYWORD, .last = BIT(EMP_SIDES_NONE + 1) - 2U, .hint = "flags of emp_sides_t"},
    {FIELD(border_color), KIND_COLOR},
    {FIELD(outline), KIND_NUMBER},
    {FIELD(outline_offset), KIND_ANY_NUMBER},
    {FIELD(outline_color), KIND_COLOR},
    {FIELD(shadow), KIND_TOKEN, EMP_SHADOW_ID_NONE, EMP_SHADOW_ID_2XL, "a shadow such as EMP_SHADOW_MD"},
    {FIELD(shadow_color), KIND_COLOR},
    {FIELD(opacity), KIND_PERCENT},
    {FIELD(backdrop_blur), KIND_TOKEN, EMP_BLUR_ID_NONE, EMP_BLUR_ID_3XL, "a blur such as EMP_BLUR_MD"},

    {FIELD(font), KIND_TOKEN, EMP_FONT_ID_SANS, EMP_FONT_ID_MONO, "a font such as EMP_FONT_SANS"},
    {FIELD(text_size), KIND_TOKEN, EMP_TEXT_ID_XS, EMP_TEXT_ID_9XL, "a text size such as EMP_TEXT_SM"},
    {FIELD(weight), KIND_TOKEN, EMP_WEIGHT_ID_THIN, EMP_WEIGHT_ID_BLACK, "a weight such as EMP_WEIGHT_BOLD"},
    {FIELD(text_color), KIND_COLOR},
    {FIELD(text_align), KIND_KEYWORD, .last = BIT(EMP_TEXT_RIGHT + 1) - 2U, .hint = "a value of emp_text_align_t"},
    {FIELD(leading), KIND_TOKEN, EMP_LEADING_ID_NONE, EMP_LEADING_ID_LOOSE, "a line height such as EMP_LEADING_TIGHT"},
    {FIELD(tracking), KIND_TOKEN, EMP_TRACKING_ID_TIGHTER, EMP_TRACKING_ID_WIDEST,
     "a letter space such as EMP_TRACKING_WIDE"},
    {FIELD(decoration), KIND_KEYWORD, .last = BIT(EMP_LINE_THROUGH + 1) - 2U, .hint = "a value of emp_decoration_t"},

    {FIELD(transition), KIND_KEYWORD, .last = BIT(EMP_TRANSITION_ALL + 1) - 2U, .hint = "a value of emp_transition_t"},
    {FIELD(duration), KIND_NUMBER},
    {FIELD(delay), KIND_NUMBER},
    {FIELD(ease), KIND_KEYWORD, .last = BIT(EMP_EASE_IN_OUT + 1) - 2U, .hint = "a value of emp_ease_t"},
};

enum { FIELD_COUNT = sizeof(fields) / sizeof(fields[0]) };

void emp_style_check_table(void)
{
    size_t end = 0;
    bool complete = true;
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        const size_t alignment = fields[i].kind == KIND_TOKEN ? sizeof(uint16_t) : sizeof(uint32_t);
        const size_t start = (end + alignment - 1U) / alignment * alignment;
        complete = complete && fields[i].offset == start;
        end = start + fields[i].size;
    }
    emp_assert(complete && end == sizeof(emp_style_values_t), "The field table is not equal to style_fields.inc.");
}

/* --- Access to a value --- */

/* A field is also a struct or an enum, thus the code copies the bytes. */
static const unsigned char *bytes_of(const emp_style_values_t *values, const field_t *field)
{
    return (const unsigned char *)values + field->offset;
}

static float read_number(const emp_style_values_t *values, const field_t *field, size_t index)
{
    float number = 0.0f;
    (void)memcpy(&number, bytes_of(values, field) + index * sizeof(number), sizeof(number));
    return number;
}

static emp_color_t read_color(const emp_style_values_t *values, const field_t *field)
{
    emp_color_t color = {0};
    (void)memcpy(&color, bytes_of(values, field), sizeof(color));
    return color;
}

/* Reads a token or a keyword. */
static uint32_t read_name(const emp_style_values_t *values, const field_t *field)
{
    if (field->kind == KIND_TOKEN) {
        uint16_t token = 0;
        (void)memcpy(&token, bytes_of(values, field), sizeof(token));
        return token;
    }
    uint32_t keyword = 0;
    (void)memcpy(&keyword, bytes_of(values, field), sizeof(keyword));
    return keyword;
}

static bool is_set(const emp_style_values_t *values, const field_t *field)
{
    switch (field->kind) {
    case KIND_COLOR: {
        const emp_color_t color = read_color(values, field);
        return color.color != 0U || color.opacity != 0U || color.rgb != 0U;
    }
    case KIND_TOKEN:
    case KIND_KEYWORD:
        return read_name(values, field) != 0U;
    default:
        return read_number(values, field, 0) != 0.0f;
    }
}

bool emp_style_has_field(const emp_style_values_t *values, size_t offset)
{
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        if (fields[i].offset == offset) {
            return is_set(values, &fields[i]);
        }
    }
    return false;
}

/* --- Check --- */

/* The special sizes start at this number. */
#define NUMBER_END 1000000.0f

static const char *check_number(field_kind_t kind, float number)
{
    if (number == EMP_ZERO) {
        return NULL;
    }
    const bool is_plain = number >= 0.0f && number < NUMBER_END; /* false for "not a number" */
    switch (kind) {
    case KIND_ANY_NUMBER:
        return is_plain || (number < 0.0f && number > -NUMBER_END) ? NULL : "a number";
    case KIND_COUNT:
        return is_plain && number >= 1.0f && number <= (float)EMP_TRACKS_MAX && floorf(number) == number
                   ? NULL
                   : "a whole number from 1 to EMP_TRACKS_MAX";
    case KIND_PERCENT:
        return is_plain && number <= 100.0f ? NULL : "a number from 0 to 100";
    case KIND_SIZE:
        return is_plain || (number > NUMBER_END && number <= EMP_FIT)
                   ? NULL
                   : "a number that is not negative, EMP_FULL, EMP_FRACTION or EMP_FIT";
    case KIND_TRACKS:
        return is_plain || number == EMP_FIT || (number > EMP_FR(0) && number < EMP_FR(100))
                   ? NULL
                   : "a number that is not negative, EMP_FR(1) to EMP_FR(99), or EMP_FIT";
    default:
        return is_plain ? NULL : "a number that is not negative";
    }
}

static const char *check_tracks(const emp_style_values_t *values, const field_t *field)
{
    const char *expected = NULL;
    for (size_t i = 0; i < EMP_TRACKS_MAX && expected == NULL; i++) {
        expected = check_number(KIND_TRACKS, read_number(values, field, i));
    }
    return expected;
}

static const char *check_color(emp_color_t color)
{
    uint32_t rgb = 0;
    const bool is_token = color.color >= EMP_COLOR_ID_BACKGROUND && color.color <= EMP_COLOR_ID_OVERLAY;
    const bool is_fixed = color.color >= EMP_COLOR_ID_TRANSPARENT && color.color <= EMP_COLOR_ID_WHITE;
    if (!is_token && !is_fixed && !emp_palette_find(color.color, &rgb)) {
        return color.color == 0U ? "a color together with its opacity" : "a color such as EMP_BLUE_500";
    }
    if (color.opacity > 100U) {
        return "a color with an opacity from 1 to 100";
    }
    if (color.rgb > (color.color == EMP_COLOR_ID_RGB ? 0xFFFFFFU : 0U)) {
        return "a color such as EMP_RGB(0x2B7FFF)";
    }
    return NULL;
}

/* Returns NULL if the value is correct. Otherwise it returns what the field accepts. */
static const char *check_field(const emp_style_values_t *values, const field_t *field)
{
    if (!is_set(values, field) && field->kind != KIND_TRACKS) {
        return NULL;
    }
    switch (field->kind) {
    case KIND_COLOR:
        return check_color(read_color(values, field));
    case KIND_TOKEN: {
        const uint32_t token = read_name(values, field);
        return token >= field->first && token <= field->last ? NULL : field->hint;
    }
    case KIND_KEYWORD: {
        const uint32_t keyword = read_name(values, field);
        return keyword < 32U && (field->last & BIT(keyword)) != 0U ? NULL : field->hint;
    }
    case KIND_TRACKS:
        return check_tracks(values, field);
    default:
        return check_number(field->kind, read_number(values, field, 0));
    }
}

/* In the order of emp_style_block_t. The text goes before the name of the field. */
static const struct {
    const char *prefix;
    size_t offset;
} blocks[EMP_STYLE_BLOCK_COUNT] = {
    {"", offsetof(emp_style_t, base)},
    {"sm.", offsetof(emp_style_t, sm)},
    {"md.", offsetof(emp_style_t, md)},
    {"lg.", offsetof(emp_style_t, lg)},
    {"hover.", offsetof(emp_style_t, hover)},
    {"focus.", offsetof(emp_style_t, focus)},
    {"pressed.", offsetof(emp_style_t, pressed)},
    {"disabled.", offsetof(emp_style_t, disabled)},
};

const emp_style_values_t *emp_style_get_block(const emp_style_t *style, emp_style_block_t block)
{
    return (const emp_style_values_t *)(const void *)((const unsigned char *)style + blocks[block].offset);
}

emp_result_t emp_style_check(const emp_style_t *style)
{
    for (size_t block = 0; block < EMP_STYLE_BLOCK_COUNT; block++) {
        const emp_style_values_t *values = emp_style_get_block(style, (emp_style_block_t)block);
        for (size_t i = 0; i < FIELD_COUNT; i++) {
            const char *expected = check_field(values, &fields[i]);
            if (expected != NULL) {
                emp_log(EMP_LOG_ERROR, "The style \"%s\" has a wrong value in the field %s%s. It must be %s.",
                        style->name != NULL ? style->name : "without a name", blocks[block].prefix, fields[i].name,
                        expected);
                return EMP_ERROR_INVALID_ARGUMENT;
            }
        }
    }
    return EMP_OK;
}

/* --- Copy and merge --- */

static void copy_field(emp_style_values_t *values, const emp_style_values_t *source, const field_t *field)
{
    unsigned char *target = (unsigned char *)values + field->offset;
    if (field->kind != KIND_COLOR) {
        (void)memcpy(target, bytes_of(source, field), field->size);
        return;
    }
    /* The struct has a byte that no member uses. It must stay 0. */
    const emp_color_t color = read_color(source, field);
    (void)memcpy(target + offsetof(emp_color_t, color), &color.color, sizeof(color.color));
    (void)memcpy(target + offsetof(emp_color_t, opacity), &color.opacity, sizeof(color.opacity));
    (void)memcpy(target + offsetof(emp_color_t, rgb), &color.rgb, sizeof(color.rgb));
}

void emp_style_copy(emp_style_t *copy, const emp_style_t *style)
{
    (void)memset(copy, 0, sizeof(*copy));
    for (size_t block = 0; block < EMP_STYLE_BLOCK_COUNT; block++) {
        const emp_style_values_t *source = emp_style_get_block(style, (emp_style_block_t)block);
        emp_style_values_t *target =
            (emp_style_values_t *)(void *)((unsigned char *)copy + blocks[block].offset);
        for (size_t i = 0; i < FIELD_COUNT; i++) {
            if (is_set(source, &fields[i])) {
                copy_field(target, source, &fields[i]);
            }
        }
    }
    copy->name = style->name;
}

/* A field for more than one side replaces the fields for one side of the earlier blocks. */
static void clear_sides(emp_style_values_t *values, const emp_style_values_t *later)
{
    if (later->pad != 0.0f) {
        values->pad_x = values->pad_y = 0.0f;
    }
    if (later->pad != 0.0f || later->pad_x != 0.0f) {
        values->pad_l = values->pad_r = 0.0f;
    }
    if (later->pad != 0.0f || later->pad_y != 0.0f) {
        values->pad_t = values->pad_b = 0.0f;
    }
    if (later->margin != 0.0f) {
        values->margin_x = values->margin_y = 0.0f;
    }
    if (later->margin != 0.0f || later->margin_x != 0.0f) {
        values->margin_l = values->margin_r = 0.0f;
    }
    if (later->margin != 0.0f || later->margin_y != 0.0f) {
        values->margin_t = values->margin_b = 0.0f;
    }
}

/* The same rule for the layout: gap is for both directions, and a number of equal tracks replaces a list of tracks. */
static void clear_tracks(emp_style_values_t *values, const emp_style_values_t *later)
{
    if (later->gap != 0.0f) {
        values->gap_x = values->gap_y = 0.0f;
    }
    if (later->cols != 0.0f) {
        (void)memset(values->col_tracks, 0, sizeof(values->col_tracks));
    }
    if (later->rows != 0.0f) {
        (void)memset(values->row_tracks, 0, sizeof(values->row_tracks));
    }
}

void emp_style_replace(emp_style_values_t *values, const emp_style_values_t *later)
{
    clear_sides(values, later);
    clear_tracks(values, later);
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        if (is_set(later, &fields[i])) {
            copy_field(values, later, &fields[i]);
        }
    }
}
