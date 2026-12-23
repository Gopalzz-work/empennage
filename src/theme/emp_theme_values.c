/* The values of a theme: which values it contains, and how a theme joins with its base theme. */

#include "theme_private.h"

#include <emp_internal/log.h>
#include <emp_internal/style.h>
#include <empennage/style.h>
#include <empennage/tokens.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* --- The table of all values --- */

enum { COLOR_COUNT = EMP_COLOR_ID_OVERLAY - EMP_COLOR_ID_BACKGROUND + 1 };

/* In the order of emp_color_tokens_t */
static const char *const color_names[] = {
    "background", "foreground", "card", "card_foreground", "popover", "popover_foreground", "primary",
    "primary_foreground", "secondary", "secondary_foreground", "muted", "muted_foreground", "accent",
    "accent_foreground", "danger", "danger_foreground", "border", "input", "ring", "selection", "overlay",
};
_Static_assert(sizeof(color_names) / sizeof(color_names[0]) == COLOR_COUNT, "Each color token has a name.");
_Static_assert(sizeof(emp_color_tokens_t) == COLOR_COUNT * sizeof(emp_color_t), "The table has all color tokens.");

static const char *const spacing_names[] = {""};
static const char *const radius_names[] = {"xs", "sm", "md", "lg", "xl", "xl2", "xl3", "xl4"};
static const char *const text_names[] = {"xs",  "sm",  "base", "lg",  "xl",  "xl2", "xl3",
                                         "xl4", "xl5", "xl6",  "xl7", "xl8", "xl9"};
static const char *const shadow_names[] = {"xs2", "xs", "sm", "md", "lg", "xl", "xl2"};

enum {
    RADIUS_COUNT = sizeof(radius_names) / sizeof(radius_names[0]),
    TEXT_COUNT = sizeof(text_names) / sizeof(text_names[0]),
    SHADOW_COUNT = sizeof(shadow_names) / sizeof(shadow_names[0])
};
_Static_assert(sizeof(emp_radius_tokens_t) == RADIUS_COUNT * sizeof(float), "The table has all radii.");
_Static_assert(sizeof(emp_text_tokens_t) == TEXT_COUNT * sizeof(emp_text_metrics_t), "The table has all text sizes.");
_Static_assert(sizeof(emp_shadow_tokens_t) == SHADOW_COUNT * sizeof(emp_shadow_values_t), "The table has all shadows.");

/* Numbers with the same limits. The name of a number is prefix, name and suffix, for example "text.base.size". */
typedef struct number_group {
    const char *prefix;
    const char *const *names;
    const char *suffix;
    size_t count;
    size_t offset; /* of the first number in emp_tokens_t */
    size_t stride; /* bytes from one number to the next one */
    float minimum;
    float maximum;
} number_group_t;

#define LENGTH_MAX 10000.0f    /* logical pixels */
#define TEXT_SIZE_MAX 1024.0f /* the limit of emp_text_font */
#define TEXT_GROUP(member) \
    "text.", text_names, "." #member, TEXT_COUNT, \
    offsetof(emp_tokens_t, text) + offsetof(emp_text_metrics_t, member), sizeof(emp_text_metrics_t)
#define SHADOW_GROUP(member) \
    "shadow.", shadow_names, "." #member, SHADOW_COUNT, \
    offsetof(emp_tokens_t, shadow) + offsetof(emp_shadow_values_t, member), sizeof(emp_shadow_values_t)

static const number_group_t groups[] = {
    {"spacing", spacing_names, "", 1, offsetof(emp_tokens_t, spacing), sizeof(float), 0, LENGTH_MAX},
    {"radius.", radius_names, "", RADIUS_COUNT, offsetof(emp_tokens_t, radius), sizeof(float), 0, LENGTH_MAX},
    {TEXT_GROUP(size), 1, TEXT_SIZE_MAX},
    {TEXT_GROUP(line_height), 0, LENGTH_MAX},
    {SHADOW_GROUP(offset_x), -LENGTH_MAX, LENGTH_MAX},
    {SHADOW_GROUP(offset_y), -LENGTH_MAX, LENGTH_MAX},
    {SHADOW_GROUP(blur), 0, LENGTH_MAX},
    {SHADOW_GROUP(spread), -LENGTH_MAX, LENGTH_MAX},
    {SHADOW_GROUP(opacity), 0, 100},
};

enum { GROUP_COUNT = sizeof(groups) / sizeof(groups[0]) };

/* Each value has the type float or emp_color_t, thus the code copies the bytes. */
static float read_number(const emp_tokens_t *tokens, const number_group_t *group, size_t index)
{
    float number = 0.0f;
    (void)memcpy(&number, (const unsigned char *)tokens + group->offset + index * group->stride, sizeof(number));
    return number;
}

static emp_color_t read_color(const emp_tokens_t *tokens, size_t index)
{
    emp_color_t color = {0};
    (void)memcpy(&color, (const unsigned char *)&tokens->color + index * sizeof(color), sizeof(color));
    return color;
}

/* --- Names --- */

static bool has_name(const char *text, const number_group_t *group, size_t index)
{
    const char *const parts[] = {group->prefix, group->names[index], group->suffix};
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        const size_t size = strlen(parts[i]);
        if (strncmp(text, parts[i], size) != 0) {
            return false;
        }
        text += size;
    }
    return *text == '\0';
}

bool emp_theme_find_number(const char *name, emp_theme_number_t *number)
{
    for (size_t i = 0; i < GROUP_COUNT; i++) {
        const number_group_t *group = &groups[i];
        for (size_t j = 0; j < group->count; j++) {
            if (has_name(name, group, j)) {
                *number = (emp_theme_number_t){
                    .offset = group->offset + j * group->stride, .minimum = group->minimum, .maximum = group->maximum};
                return true;
            }
        }
    }
    return false;
}

bool emp_theme_find_color(const char *name, size_t *offset)
{
    static const char prefix[] = "color.";
    const size_t size = sizeof(prefix) - 1U;
    for (size_t i = 0; i < COLOR_COUNT && strncmp(name, prefix, size) == 0; i++) {
        if (strcmp(name + size, color_names[i]) == 0) {
            *offset = offsetof(emp_tokens_t, color) + i * sizeof(emp_color_t);
            return true;
        }
    }
    return false;
}

/* --- Check --- */

const char *emp_theme_name(const emp_theme_t *theme)
{
    return theme->name != NULL ? theme->name : "without a name";
}

static bool is_theme_color(emp_color_t color)
{
    return color.color >= EMP_COLOR_ID_BACKGROUND && color.color <= EMP_COLOR_ID_OVERLAY;
}

static bool is_valid_color(emp_color_t color)
{
    if (color.color == 0U) {
        return color.opacity == 0U && color.mix == 0U && color.rgb == 0U; /* not set */
    }
    lv_color32_t value;
    return !is_theme_color(color) && color.opacity <= 100U && color.mix == 0U &&
           color.rgb <= (color.color == EMP_COLOR_ID_RGB ? 0xFFFFFFU : 0U) &&
           emp_color_value(color, &value) == EMP_OK;
}

static emp_result_t check_colors(const emp_theme_t *theme)
{
    for (size_t i = 0; i < COLOR_COUNT; i++) {
        if (!is_valid_color(read_color(&theme->tokens, i))) {
            emp_log(EMP_LOG_ERROR,
                    "The theme \"%s\" has a wrong value in color.%s. It must be a palette color or a fixed color, "
                    "such as EMP_BLUE_500 or EMP_RGB(0x2B7FFF), with an opacity up to 100 and without a mix.",
                    emp_theme_name(theme), color_names[i]);
            return EMP_ERROR_INVALID_ARGUMENT;
        }
    }
    return EMP_OK;
}

static emp_result_t check_group(const emp_theme_t *theme, const number_group_t *group)
{
    for (size_t i = 0; i < group->count; i++) {
        const float number = read_number(&theme->tokens, group, i);
        const float value = number == EMP_ZERO ? 0.0f : number;
        const bool is_set = number != 0.0f;                                        /* also true for "not a number" */
        const bool is_in_range = value >= group->minimum && value <= group->maximum; /* false for "not a number" */
        if (is_set && !is_in_range) {
            emp_log(EMP_LOG_ERROR, "The theme \"%s\" has a wrong value in %s%s%s. It must be a number from %g to %g.",
                    emp_theme_name(theme), group->prefix, group->names[i], group->suffix, (double)group->minimum,
                    (double)group->maximum);
            return EMP_ERROR_INVALID_ARGUMENT;
        }
    }
    return EMP_OK;
}

static emp_result_t check_font(const emp_theme_t *theme, const char *token, const char name[EMP_FONT_FAMILY_MAX])
{
    if (memchr(name, '\0', EMP_FONT_FAMILY_MAX) != NULL) {
        return EMP_OK;
    }
    emp_log(EMP_LOG_ERROR, "The theme \"%s\" has a wrong value in font.%s. The name must have a terminator.",
            emp_theme_name(theme), token);
    return EMP_ERROR_INVALID_ARGUMENT;
}

emp_result_t emp_theme_check(const emp_theme_t *theme)
{
    emp_result_t result = check_colors(theme);
    for (size_t i = 0; i < GROUP_COUNT && result == EMP_OK; i++) {
        result = check_group(theme, &groups[i]);
    }
    const emp_font_tokens_t *font = &theme->tokens.font;
    result = result == EMP_OK ? check_font(theme, "sans", font->sans) : result;
    result = result == EMP_OK ? check_font(theme, "serif", font->serif) : result;
    return result == EMP_OK ? check_font(theme, "mono", font->mono) : result;
}

/* --- Join --- */

static void fill_group(emp_tokens_t *tokens, const emp_tokens_t *base, const number_group_t *group)
{
    for (size_t i = 0; i < group->count; i++) {
        if (read_number(tokens, group, i) == 0.0f) {
            const float number = read_number(base, group, i);
            (void)memcpy((unsigned char *)tokens + group->offset + i * group->stride, &number, sizeof(number));
        }
    }
}

static void fill_font(char name[EMP_FONT_FAMILY_MAX], const char base[EMP_FONT_FAMILY_MAX])
{
    if (name[0] == '\0') {
        (void)memcpy(name, base, EMP_FONT_FAMILY_MAX);
    }
}

void emp_theme_fill(emp_tokens_t *tokens, const emp_tokens_t *base)
{
    for (size_t i = 0; i < COLOR_COUNT; i++) {
        if (read_color(tokens, i).color == 0U) {
            const emp_color_t color = read_color(base, i);
            (void)memcpy((unsigned char *)&tokens->color + i * sizeof(color), &color, sizeof(color));
        }
    }
    for (size_t i = 0; i < GROUP_COUNT; i++) {
        fill_group(tokens, base, &groups[i]);
    }
    fill_font(tokens->font.sans, base->font.sans);
    fill_font(tokens->font.serif, base->font.serif);
    fill_font(tokens->font.mono, base->font.mono);
}
