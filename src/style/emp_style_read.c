/* Sets a field of a style from its name and a text. The MCP server uses it, because an agent writes styles as text.
 *
 * The forms of the values are those of C, thus the agent can copy a style into a source file. */

#include "style_private.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NAME_MAX_SIZE = 48 };

/* Reads a whole number at the start of the text, also in the form 0x2B7FFF. Moves the text behind it. */
static bool read_integer(const char **text, uint32_t limit, uint32_t *number)
{
    *text += strspn(*text, " ");
    if (**text < '0' || **text > '9') {
        return false;
    }
    char *end = NULL;
    const unsigned long value = strtoul(*text, &end, 0);
    *text = end + strspn(end, " ");
    *number = (uint32_t)value;
    return value <= limit;
}

/* Reads "NAME(1)" or "NAME(1, 2)". */
static bool read_call(const char *text, const char *name, uint32_t limit, uint32_t *numbers, size_t count)
{
    const size_t length = strlen(name);
    if (strncmp(text, name, length) != 0 || text[length] != '(') {
        return false;
    }
    text += length + 1U;
    for (size_t i = 0; i < count; i++) {
        if (!read_integer(&text, limit, &numbers[i]) || *text != (i + 1U < count ? ',' : ')')) {
            return false;
        }
        text++;
    }
    return *text == '\0';
}

static bool read_float(emp_style_input_t input, float *number)
{
    uint32_t numbers[2] = {0};
    if (input.text == NULL) {
        *number = (float)input.number;
        return isfinite(input.number) != 0;
    }
    if (strcmp(input.text, "EMP_ZERO") == 0) {
        *number = EMP_ZERO;
    } else if (strcmp(input.text, "EMP_FULL") == 0) {
        *number = EMP_FULL;
    } else if (strcmp(input.text, "EMP_FIT") == 0) {
        *number = EMP_FIT;
    } else if (read_call(input.text, "EMP_FRACTION", 1000, numbers, 2) && numbers[1] > 0U) {
        *number = EMP_FRACTION(numbers[0], numbers[1]);
    } else if (read_call(input.text, "EMP_FR", 99, numbers, 1)) {
        *number = EMP_FR(numbers[0]);
    } else {
        return false;
    }
    return true;
}

static bool read_color(const char *text, emp_color_t *color)
{
    uint32_t rgb = 0;
    if (read_call(text, "EMP_RGB", 0xFFFFFF, &rgb, 1)) {
        *color = (emp_color_t)EMP_RGB(rgb);
        return true;
    }
    return emp_find_color(text, color);
}

static uint32_t find_side(const char *name)
{
    static const struct {
        const char *name;
        uint32_t side;
    } sides[] = {
        {"EMP_SIDE_TOP", EMP_SIDE_TOP},       {"EMP_SIDE_RIGHT", EMP_SIDE_RIGHT}, {"EMP_SIDE_BOTTOM", EMP_SIDE_BOTTOM},
        {"EMP_SIDE_LEFT", EMP_SIDE_LEFT},     {"EMP_SIDES_ALL", EMP_SIDES_ALL},   {"EMP_SIDES_NONE", EMP_SIDES_NONE},
    };
    for (size_t i = 0; i < sizeof(sides) / sizeof(sides[0]); i++) {
        if (strcmp(sides[i].name, name) == 0) {
            return sides[i].side;
        }
    }
    return 0;
}

/* Reads names with "|" between them. Returns 0 after an error. */
static uint32_t read_sides(const char *text)
{
    uint32_t sides = 0;
    while (*text != '\0') {
        text += strspn(text, " |");
        const size_t length = strcspn(text, " |");
        char name[NAME_MAX_SIZE];
        (void)snprintf(name, sizeof(name), "%.*s", (int)(length < sizeof(name) ? length : sizeof(name) - 1U), text);
        const uint32_t side = find_side(name);
        if (side == 0U) {
            return 0;
        }
        sides |= side;
        text += length;
        text += strspn(text, " ");
    }
    return sides;
}

/* Writes the value into the field. Returns false if the input has the wrong form. */
static bool write_value(unsigned char *place, const emp_field_t *field, size_t index, emp_style_input_t input)
{
    switch (field->kind) {
    case EMP_FIELD_COLOR: {
        emp_color_t color = {0};
        emp_color_t old = {0};
        (void)memcpy(&old, place, sizeof(old));
        const bool is_color = input.text != NULL && read_color(input.text, &color);
        color.opacity = old.opacity; /* The order of "bg" and "bg.opacity" has no effect. */
        color.mix = old.mix;
        (void)memcpy(place, &color, sizeof(color));
        return is_color;
    }
    case EMP_FIELD_TOKEN: {
        const uint32_t number = input.text != NULL ? emp_find_name(input.text, field->first, field->last) : 0U;
        const uint16_t token = (uint16_t)number;
        (void)memcpy(place, &token, sizeof(token));
        return token != 0U;
    }
    case EMP_FIELD_KEYWORD:
    case EMP_FIELD_SIDES: {
        uint32_t number = 0;
        if (input.text != NULL) {
            number = field->kind == EMP_FIELD_SIDES ? read_sides(input.text)
                                                    : emp_find_name(input.text, field->first, field->last);
        }
        (void)memcpy(place, &number, sizeof(number));
        return number != 0U;
    }
    default: {
        float number = 0.0f;
        const bool is_number = read_float(input, &number);
        (void)memcpy(place + index * sizeof(number), &number, sizeof(number));
        return is_number;
    }
    }
}

/* Sets the opacity or the mix of a color. */
static bool write_color_member(unsigned char *place, const char *member, emp_style_input_t input)
{
    emp_color_t color = {0};
    (void)memcpy(&color, place, sizeof(color));
    const bool is_opacity = strcmp(member, "opacity") == 0;
    const double minimum = is_opacity ? 1.0 : 0.0;
    if (input.text != NULL || !(input.number >= minimum) || input.number > 100.0) {
        return false;
    }
    if (is_opacity) {
        color.opacity = (uint8_t)input.number;
    } else {
        color.mix = (uint8_t)input.number;
    }
    (void)memcpy(place, &color, sizeof(color));
    return true;
}

static const char *expected_value(const emp_style_values_t *values, const emp_field_t *field)
{
    if (field->hint != NULL) {
        return field->hint;
    }
    if (field->kind == EMP_FIELD_COLOR) {
        return "a color such as EMP_PRIMARY, EMP_BLUE_500 or EMP_RGB(0x2B7FFF)";
    }
    const char *expected = emp_style_field_error(values, field);
    return expected != NULL ? expected : "a number, or a special size such as EMP_FULL, EMP_FIT or EMP_FRACTION(1, 2)";
}

emp_result_t emp_style_read_field(emp_style_t *style, const char *block, const char *field, size_t index,
                                  emp_style_input_t input, char *error, size_t error_size)
{
    emp_style_block_t block_id = EMP_BLOCK_BASE;
    if (block != NULL && !emp_style_find_block(block, &block_id)) {
        (void)snprintf(error, error_size, "A style has no block \"%s\".", block);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    char name[NAME_MAX_SIZE];
    const char *member = strchr(field, '.');
    const size_t length = member != NULL ? (size_t)(member - field) : strlen(field);
    (void)snprintf(name, sizeof(name), "%.*s", (int)(length < sizeof(name) ? length : sizeof(name) - 1U), field);
    const emp_field_t *found = emp_style_find_field(name);
    const bool is_member = member == NULL || strcmp(member, ".opacity") == 0 || strcmp(member, ".mix") == 0;
    if (found == NULL || !is_member || (member != NULL && found->kind != EMP_FIELD_COLOR)) {
        (void)snprintf(error, error_size, "A style has no field \"%s\". docs/styles.md lists the fields.", field);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (index >= (found->kind == EMP_FIELD_TRACKS ? (size_t)EMP_TRACKS_MAX : 1U)) {
        (void)snprintf(error, error_size, "The field \"%s\" has too many values.", field);
        return EMP_ERROR_LIMIT_REACHED;
    }
    const size_t block_offset = (size_t)((const unsigned char *)emp_style_get_block(style, block_id) -
                                         (const unsigned char *)style);
    unsigned char *place = (unsigned char *)style + block_offset + found->offset;
    const bool is_written = member != NULL ? write_color_member(place, member + 1, input)
                                           : write_value(place, found, index, input);
    const emp_style_values_t *values = emp_style_get_block(style, block_id);
    if (member != NULL) {
        if (!is_written) {
            (void)snprintf(error, error_size, "The value of \"%s\" is wrong. It must be a number from %s to 100.", field,
                           strcmp(member, ".opacity") == 0 ? "1" : "0");
        }
        return is_written ? EMP_OK : EMP_ERROR_INVALID_ARGUMENT;
    }
    if (is_written && input.text == NULL && input.number == 0.0) {
        (void)snprintf(error, error_size, "The value 0 of \"%s\" means \"not set\". For zero, use \"EMP_ZERO\".", field);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (!is_written || emp_style_field_error(values, found) != NULL) {
        (void)snprintf(error, error_size, "The value of \"%s\" is wrong. It must be %s.", field,
                       expected_value(values, found));
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return EMP_OK;
}
