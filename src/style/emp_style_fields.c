/* The table of all style fields: the check of the values, the copy and the merge rule use it. */

#include "style_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#define FIELD(field_name) \
    .name = #field_name, .offset = offsetof(emp_style_values_t, field_name), \
    .size = sizeof(((emp_style_values_t *)0)->field_name)

/* In the order of style_fields.inc */
static const emp_field_t fields[] = {
    {FIELD(flow), EMP_FIELD_KEYWORD, EMP_FLOW_NONE, EMP_GRID, "a value of emp_flow_t"},
    {FIELD(justify), EMP_FIELD_KEYWORD, EMP_START, EMP_EVENLY, "a value of emp_align_t, but not EMP_STRETCH",
     .no_stretch = true},
    {FIELD(items), EMP_FIELD_KEYWORD, EMP_START, EMP_END, "EMP_START, EMP_CENTER or EMP_END"},
    {FIELD(content), EMP_FIELD_KEYWORD, EMP_START, EMP_EVENLY, "a value of emp_align_t, but not EMP_STRETCH",
     .no_stretch = true},
    {FIELD(gap), EMP_FIELD_NUMBER},
    {FIELD(gap_x), EMP_FIELD_NUMBER},
    {FIELD(gap_y), EMP_FIELD_NUMBER},
    {FIELD(cols), EMP_FIELD_COUNT},
    {FIELD(rows), EMP_FIELD_COUNT},
    {FIELD(col_tracks), EMP_FIELD_TRACKS},
    {FIELD(row_tracks), EMP_FIELD_TRACKS},

    {FIELD(grow), EMP_FIELD_NUMBER},
    {FIELD(col_start), EMP_FIELD_COUNT},
    {FIELD(row_start), EMP_FIELD_COUNT},
    {FIELD(col_span), EMP_FIELD_COUNT},
    {FIELD(row_span), EMP_FIELD_COUNT},
    {FIELD(justify_self), EMP_FIELD_KEYWORD, EMP_START, EMP_STRETCH, "EMP_START, EMP_CENTER, EMP_END or EMP_STRETCH"},
    {FIELD(self), EMP_FIELD_KEYWORD, EMP_START, EMP_STRETCH, "EMP_START, EMP_CENTER, EMP_END or EMP_STRETCH"},
    {FIELD(left), EMP_FIELD_ANY_NUMBER},
    {FIELD(top), EMP_FIELD_ANY_NUMBER},
    {FIELD(translate_x), EMP_FIELD_ANY_NUMBER},
    {FIELD(translate_y), EMP_FIELD_ANY_NUMBER},

    {FIELD(w), EMP_FIELD_SIZE},
    {FIELD(h), EMP_FIELD_SIZE},
    {FIELD(min_w), EMP_FIELD_SIZE},
    {FIELD(min_h), EMP_FIELD_SIZE},
    {FIELD(max_w), EMP_FIELD_SIZE},
    {FIELD(max_h), EMP_FIELD_SIZE},

    {FIELD(pad), EMP_FIELD_NUMBER},
    {FIELD(pad_x), EMP_FIELD_NUMBER},
    {FIELD(pad_y), EMP_FIELD_NUMBER},
    {FIELD(pad_t), EMP_FIELD_NUMBER},
    {FIELD(pad_r), EMP_FIELD_NUMBER},
    {FIELD(pad_b), EMP_FIELD_NUMBER},
    {FIELD(pad_l), EMP_FIELD_NUMBER},
    {FIELD(margin), EMP_FIELD_ANY_NUMBER},
    {FIELD(margin_x), EMP_FIELD_ANY_NUMBER},
    {FIELD(margin_y), EMP_FIELD_ANY_NUMBER},
    {FIELD(margin_t), EMP_FIELD_ANY_NUMBER},
    {FIELD(margin_r), EMP_FIELD_ANY_NUMBER},
    {FIELD(margin_b), EMP_FIELD_ANY_NUMBER},
    {FIELD(margin_l), EMP_FIELD_ANY_NUMBER},

    {FIELD(bg), EMP_FIELD_COLOR},
    {FIELD(gradient), EMP_FIELD_KEYWORD, EMP_GRADIENT_NONE, EMP_GRADIENT_TO_TOP, "a value of emp_gradient_t"},
    {FIELD(from), EMP_FIELD_COLOR},
    {FIELD(to), EMP_FIELD_COLOR},
    {FIELD(radius), EMP_FIELD_TOKEN, EMP_RADIUS_ID_NONE, EMP_RADIUS_ID_FULL, "a radius such as EMP_RADIUS_MD"},
    {FIELD(clip), EMP_FIELD_KEYWORD, EMP_CLIP_SQUARE, EMP_CLIP_ROUNDED, "a value of emp_clip_t"},
    {FIELD(border), EMP_FIELD_NUMBER},
    {FIELD(border_sides), EMP_FIELD_SIDES, .hint = "flags of emp_sides_t"},
    {FIELD(border_color), EMP_FIELD_COLOR},
    {FIELD(outline), EMP_FIELD_NUMBER},
    {FIELD(outline_offset), EMP_FIELD_ANY_NUMBER},
    {FIELD(outline_color), EMP_FIELD_COLOR},
    {FIELD(shadow), EMP_FIELD_TOKEN, EMP_SHADOW_ID_NONE, EMP_SHADOW_ID_2XL, "a shadow such as EMP_SHADOW_MD"},
    {FIELD(shadow_color), EMP_FIELD_COLOR},
    {FIELD(opacity), EMP_FIELD_PERCENT},
    {FIELD(backdrop_blur), EMP_FIELD_TOKEN, EMP_BLUR_ID_NONE, EMP_BLUR_ID_3XL, "a blur such as EMP_BLUR_MD"},

    {FIELD(font), EMP_FIELD_TOKEN, EMP_FONT_ID_SANS, EMP_FONT_ID_MONO, "a font such as EMP_FONT_SANS"},
    {FIELD(text_size), EMP_FIELD_TOKEN, EMP_TEXT_ID_XS, EMP_TEXT_ID_9XL, "a text size such as EMP_TEXT_SM"},
    {FIELD(weight), EMP_FIELD_TOKEN, EMP_WEIGHT_ID_THIN, EMP_WEIGHT_ID_BLACK, "a weight such as EMP_WEIGHT_BOLD"},
    {FIELD(text_color), EMP_FIELD_COLOR},
    {FIELD(text_align), EMP_FIELD_KEYWORD, EMP_TEXT_LEFT, EMP_TEXT_RIGHT, "a value of emp_text_align_t"},
    {FIELD(leading), EMP_FIELD_TOKEN, EMP_LEADING_ID_NONE, EMP_LEADING_ID_LOOSE, "a line height such as EMP_LEADING_TIGHT"},
    {FIELD(tracking), EMP_FIELD_TOKEN, EMP_TRACKING_ID_TIGHTER, EMP_TRACKING_ID_WIDEST,
     "a letter space such as EMP_TRACKING_WIDE"},
    {FIELD(decoration), EMP_FIELD_KEYWORD, EMP_NO_UNDERLINE, EMP_LINE_THROUGH, "a value of emp_decoration_t"},

    {FIELD(transition), EMP_FIELD_KEYWORD, EMP_TRANSITION_NONE, EMP_TRANSITION_ALL, "a value of emp_transition_t"},
    {FIELD(duration), EMP_FIELD_NUMBER},
    {FIELD(delay), EMP_FIELD_NUMBER},
    {FIELD(ease), EMP_FIELD_KEYWORD, EMP_EASE_LINEAR, EMP_EASE_IN_OUT, "a value of emp_ease_t"},
};

enum { FIELD_COUNT = sizeof(fields) / sizeof(fields[0]) };

void emp_style_check_table(void)
{
    size_t end = 0;
    bool complete = true;
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        const size_t alignment = fields[i].kind == EMP_FIELD_TOKEN ? sizeof(uint16_t) : sizeof(uint32_t);
        const size_t start = (end + alignment - 1U) / alignment * alignment;
        complete = complete && fields[i].offset == start;
        end = start + fields[i].size;
    }
    emp_assert(complete && end == sizeof(emp_style_values_t), "The field table is not equal to style_fields.inc.");
}

/* --- Access to a value --- */

/* A field is also a struct or an enum, thus the code copies the bytes. */
static const unsigned char *bytes_of(const emp_style_values_t *values, const emp_field_t *field)
{
    return (const unsigned char *)values + field->offset;
}

static float read_number(const emp_style_values_t *values, const emp_field_t *field, size_t index)
{
    float number = 0.0f;
    (void)memcpy(&number, bytes_of(values, field) + index * sizeof(number), sizeof(number));
    return number;
}

static emp_color_t read_color(const emp_style_values_t *values, const emp_field_t *field)
{
    emp_color_t color = {0};
    (void)memcpy(&color, bytes_of(values, field), sizeof(color));
    return color;
}

/* Reads a token or a keyword. */
static uint32_t read_name(const emp_style_values_t *values, const emp_field_t *field)
{
    if (field->kind == EMP_FIELD_TOKEN) {
        uint16_t token = 0;
        (void)memcpy(&token, bytes_of(values, field), sizeof(token));
        return token;
    }
    uint32_t keyword = 0;
    (void)memcpy(&keyword, bytes_of(values, field), sizeof(keyword));
    return keyword;
}

static bool is_set(const emp_style_values_t *values, const emp_field_t *field)
{
    switch (field->kind) {
    case EMP_FIELD_COLOR: {
        const emp_color_t color = read_color(values, field);
        return color.color != 0U || color.opacity != 0U || color.mix != 0U || color.rgb != 0U;
    }
    case EMP_FIELD_TOKEN:
    case EMP_FIELD_KEYWORD:
    case EMP_FIELD_SIDES:
        return read_name(values, field) != 0U;
    default:
        return read_number(values, field, 0) != 0.0f;
    }
}

const emp_field_t *emp_style_find_field(const char *name)
{
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        if (strcmp(fields[i].name, name) == 0) {
            return &fields[i];
        }
    }
    return NULL;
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

static const char *check_number(emp_field_kind_t kind, float number)
{
    if (number == EMP_ZERO) {
        return NULL;
    }
    const bool is_plain = number >= 0.0f && number < NUMBER_END; /* false for "not a number" */
    switch (kind) {
    case EMP_FIELD_ANY_NUMBER:
        return is_plain || (number < 0.0f && number > -NUMBER_END) ? NULL : "a number";
    case EMP_FIELD_COUNT:
        return is_plain && number >= 1.0f && number <= (float)EMP_TRACKS_MAX && floorf(number) == number
                   ? NULL
                   : "a whole number from 1 to EMP_TRACKS_MAX";
    case EMP_FIELD_PERCENT:
        return is_plain && number <= 100.0f ? NULL : "a number from 0 to 100";
    case EMP_FIELD_SIZE:
        return is_plain || (number > NUMBER_END && number <= EMP_FIT)
                   ? NULL
                   : "a number that is not negative, EMP_FULL, EMP_FRACTION or EMP_FIT";
    case EMP_FIELD_TRACKS:
        return is_plain || number == EMP_FIT || (number > EMP_FR(0) && number < EMP_FR(100))
                   ? NULL
                   : "a number that is not negative, EMP_FR(1) to EMP_FR(99), or EMP_FIT";
    default:
        return is_plain ? NULL : "a number that is not negative";
    }
}

static const char *check_tracks(const emp_style_values_t *values, const emp_field_t *field)
{
    const char *expected = NULL;
    for (size_t i = 0; i < EMP_TRACKS_MAX && expected == NULL; i++) {
        expected = check_number(EMP_FIELD_TRACKS, read_number(values, field, i));
    }
    return expected;
}

static const char *check_color(emp_color_t color)
{
    uint32_t rgb = 0;
    const bool is_token = color.color >= EMP_COLOR_ID_BACKGROUND && color.color <= EMP_COLOR_ID_OVERLAY;
    const bool is_fixed = color.color >= EMP_COLOR_ID_TRANSPARENT && color.color <= EMP_COLOR_ID_WHITE;
    if (!is_token && !is_fixed && !emp_palette_find(color.color, &rgb)) {
        return color.color == 0U ? "a color together with its opacity or its mix" : "a color such as EMP_BLUE_500";
    }
    if (color.opacity > 100U) {
        return "a color with an opacity from 1 to 100";
    }
    if (color.mix > 100U) {
        return "a color with a mix from 0 to 100";
    }
    if (color.rgb > (color.color == EMP_COLOR_ID_RGB ? 0xFFFFFFU : 0U)) {
        return "a color such as EMP_RGB(0x2B7FFF)";
    }
    return NULL;
}

const char *emp_style_field_error(const emp_style_values_t *values, const emp_field_t *field)
{
    if (!is_set(values, field) && field->kind != EMP_FIELD_TRACKS) {
        return NULL;
    }
    switch (field->kind) {
    case EMP_FIELD_COLOR:
        return check_color(read_color(values, field));
    case EMP_FIELD_TOKEN:
    case EMP_FIELD_KEYWORD: {
        const uint32_t name = read_name(values, field);
        const bool is_refused = field->no_stretch && name == EMP_STRETCH;
        return name >= field->first && name <= field->last && !is_refused ? NULL : field->hint;
    }
    case EMP_FIELD_SIDES: {
        const uint32_t sides = read_name(values, field);
        return (sides & ~(uint32_t)EMP_SIDES_ALL) == 0U || sides == EMP_SIDES_NONE ? NULL : field->hint;
    }
    case EMP_FIELD_TRACKS:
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

bool emp_style_find_block(const char *name, emp_style_block_t *block)
{
    for (size_t i = EMP_BLOCK_SM; i < EMP_STYLE_BLOCK_COUNT; i++) {
        const size_t length = strlen(blocks[i].prefix) - 1U; /* without the point */
        if (strlen(name) == length && strncmp(name, blocks[i].prefix, length) == 0) {
            *block = (emp_style_block_t)i;
            return true;
        }
    }
    return false;
}

const emp_style_values_t *emp_style_get_block(const emp_style_t *style, emp_style_block_t block)
{
    return (const emp_style_values_t *)(const void *)((const unsigned char *)style + blocks[block].offset);
}

bool emp_style_has_error(const emp_style_t *style, char *text, size_t size)
{
    for (size_t block = 0; block < EMP_STYLE_BLOCK_COUNT; block++) {
        const emp_style_values_t *values = emp_style_get_block(style, (emp_style_block_t)block);
        for (size_t i = 0; i < FIELD_COUNT; i++) {
            const char *expected = emp_style_field_error(values, &fields[i]);
            if (expected != NULL) {
                (void)snprintf(text, size, "The style \"%s\" has a wrong value in the field %s%s. It must be %s.",
                               style->name != NULL ? style->name : "without a name", blocks[block].prefix,
                               fields[i].name, expected);
                return true;
            }
        }
    }
    return false;
}

emp_result_t emp_style_check(const emp_style_t *style)
{
    char text[EMP_LOG_MESSAGE_MAX];
    if (emp_style_has_error(style, text, sizeof(text))) {
        emp_log(EMP_LOG_ERROR, "%s", text);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return EMP_OK;
}

/* --- Copy and merge --- */

/* A byte that no member uses can have any value. memcmp could then not compare two copies. */
_Static_assert(sizeof(emp_color_t) == sizeof(uint16_t) + 2U * sizeof(uint8_t) + sizeof(uint32_t),
               "The members of a color use all of its bytes.");

static void copy_field(emp_style_values_t *values, const emp_style_values_t *source, const emp_field_t *field)
{
    (void)memcpy((unsigned char *)values + field->offset, bytes_of(source, field), field->size);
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
