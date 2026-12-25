/* A style field from its name and a text. The expected value is the same text, compiled as C. */

#include <emp_internal/style.h>
#include <empennage/testkit.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static char error[256];

static emp_result_t read_text(emp_style_t *style, const char *block, const char *field, const char *text)
{
    error[0] = '\0';
    return emp_style_read_field(style, block, field, 0, (emp_style_input_t){.text = text}, error, sizeof(error));
}

static emp_result_t read_number(emp_style_t *style, const char *field, double number)
{
    error[0] = '\0';
    return emp_style_read_field(style, NULL, field, 0, (emp_style_input_t){.number = number}, error, sizeof(error));
}

/* A field and its value. The compiler and the reader get the same text. */
typedef struct field_case {
    const char *field;
    const char *text; /* NULL: number */
    double number;
    size_t offset;
    size_t size;
    emp_style_t expected;
} field_case_t;

#define PLACE(field) offsetof(emp_style_t, field), sizeof(((emp_style_t *)0)->field)
#define TEXT(field, ...) {#field, #__VA_ARGS__, 0, PLACE(field), {.field = __VA_ARGS__}}
#define NUMBER(field, value) {#field, NULL, value, PLACE(field), {.field = value}}

static const field_case_t cases[] = {
    TEXT(flow, EMP_ROW_WRAP),
    TEXT(flow, EMP_FLOW_NONE),
    TEXT(justify, EMP_BETWEEN),
    TEXT(items, EMP_CENTER),
    TEXT(content, EMP_EVENLY),
    TEXT(justify_self, EMP_STRETCH),
    TEXT(self, EMP_END),
    TEXT(w, EMP_FULL),
    TEXT(h, EMP_FIT),
    TEXT(min_w, EMP_FRACTION(1, 3)),
    TEXT(max_w, EMP_ZERO),
    TEXT(bg, EMP_BLUE_500),
    TEXT(bg, EMP_TAUPE_950),
    TEXT(bg, EMP_RED_50),
    TEXT(from, EMP_CARD_FOREGROUND),
    TEXT(to, EMP_TRANSPARENT),
    TEXT(border_color, EMP_RGB(0x2B7FFF)),
    TEXT(outline_color, EMP_WHITE),
    TEXT(shadow_color, EMP_BLACK),
    TEXT(gradient, EMP_GRADIENT_TO_TOP),
    TEXT(radius, EMP_RADIUS_FULL),
    TEXT(clip, EMP_CLIP_ROUNDED),
    TEXT(border_sides, EMP_SIDE_TOP | EMP_SIDE_LEFT),
    TEXT(border_sides, EMP_SIDES_NONE),
    TEXT(shadow, EMP_SHADOW_2XL),
    TEXT(backdrop_blur, EMP_BLUR_MD),
    TEXT(font, EMP_FONT_MONO),
    TEXT(text_size, EMP_TEXT_BASE),
    TEXT(weight, EMP_WEIGHT_SEMIBOLD),
    TEXT(text_color, EMP_MUTED_FOREGROUND),
    TEXT(text_align, EMP_TEXT_CENTER),
    TEXT(leading, EMP_LEADING_NORMAL),
    TEXT(tracking, EMP_TRACKING_NORMAL),
    TEXT(decoration, EMP_UNDERLINE),
    TEXT(transition, EMP_TRANSITION_COLORS),
    TEXT(ease, EMP_EASE_IN_OUT),

    NUMBER(gap, 1.5f),
    NUMBER(gap_x, 2),
    NUMBER(gap_y, 2),
    NUMBER(cols, 3),
    NUMBER(rows, 12),
    NUMBER(grow, 1),
    NUMBER(col_start, 1),
    NUMBER(row_start, 2),
    NUMBER(col_span, 2),
    NUMBER(row_span, 2),
    NUMBER(left, -4),
    NUMBER(top, 4),
    NUMBER(translate_x, -1),
    NUMBER(translate_y, 1),
    NUMBER(min_h, 10),
    NUMBER(max_h, 20),
    NUMBER(pad, 4),
    NUMBER(pad_x, 4),
    NUMBER(pad_y, 4),
    NUMBER(pad_t, 4),
    NUMBER(pad_r, 4),
    NUMBER(pad_b, 4),
    NUMBER(pad_l, 4),
    NUMBER(margin, -2),
    NUMBER(margin_x, 2),
    NUMBER(margin_y, 2),
    NUMBER(margin_t, 2),
    NUMBER(margin_r, 2),
    NUMBER(margin_b, 2),
    NUMBER(margin_l, 2),
    NUMBER(border, 1),
    NUMBER(outline, 2),
    NUMBER(outline_offset, -1),
    NUMBER(opacity, 50),
    NUMBER(duration, 150),
    NUMBER(delay, 10),
};

/* The members of a style have no unused bytes between them, thus memcmp can compare a field. */
static void check_values(void)
{
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        const field_case_t *one = &cases[i];
        emp_style_t style = {0};
        const emp_result_t result = one->text != NULL ? read_text(&style, NULL, one->field, one->text)
                                                      : read_number(&style, one->field, one->number);
        const bool is_equal = memcmp((const unsigned char *)&style + one->offset,
                                     (const unsigned char *)&one->expected + one->offset, one->size) == 0;
        if (result != EMP_OK || !is_equal) {
            (void)printf("%s = %s, %g: %s\n", one->field, one->text != NULL ? one->text : "", one->number, error);
        }
        emp_check(result == EMP_OK && is_equal, "the text gives the same value as C");
    }
}

static void check_members_and_blocks(void)
{
    emp_style_t style = {0};
    emp_check(read_number(&style, "bg.opacity", 90) == EMP_OK && read_number(&style, "bg.mix", 15) == EMP_OK &&
                  read_text(&style, NULL, "bg", "EMP_PRIMARY") == EMP_OK && style.bg.opacity == 90U &&
                  style.bg.mix == 15U && style.bg.color == EMP_COLOR_ID_PRIMARY,
              "a color has an opacity and a mix, in each order");
    emp_check(read_text(&style, "hover", "bg", "EMP_ACCENT") == EMP_OK &&
                  style.hover.bg.color == EMP_COLOR_ID_ACCENT && read_text(&style, "lg", "w", "EMP_FULL") == EMP_OK &&
                  style.lg.w == EMP_FULL,
              "a block has its own values");
    const emp_style_input_t share = {.text = "EMP_FR(2)"};
    const emp_style_input_t steps = {.number = 40};
    emp_check(emp_style_read_field(&style, NULL, "col_tracks", 0, share, error, sizeof(error)) == EMP_OK &&
                  emp_style_read_field(&style, NULL, "col_tracks", 1, steps, error, sizeof(error)) == EMP_OK &&
                  style.col_tracks[0] == EMP_FR(2) && style.col_tracks[1] == 40.0f,
              "tracks are a list");
    emp_check(emp_style_read_field(&style, NULL, "col_tracks", EMP_TRACKS_MAX, steps, error, sizeof(error)) ==
                  EMP_ERROR_LIMIT_REACHED,
              "a list has a limit");
}

static void check_wrong(const char *block, const char *field, const char *text, const char *name)
{
    emp_style_t style = {0};
    const bool is_refused = read_text(&style, block, field, text) == EMP_ERROR_INVALID_ARGUMENT;
    if (!is_refused || strstr(error, name) == NULL) {
        (void)printf("%s = %s: %s\n", field, text, error);
    }
    emp_check(is_refused && strstr(error, name) != NULL, "a wrong input gives an error that names it");
}

static void check_errors(void)
{
    check_wrong(NULL, "padding", "EMP_FULL", "\"padding\"");
    check_wrong("active", "pad", "EMP_ZERO", "\"active\"");
    check_wrong(NULL, "bg", "blue", "\"bg\"");
    check_wrong(NULL, "bg", "EMP_BLUE_501", "EMP_BLUE_500");
    check_wrong(NULL, "bg", "EMP_RGB(0x1000000)", "\"bg\"");
    check_wrong(NULL, "bg", "", "\"bg\"");
    check_wrong(NULL, "radius", "EMP_SHADOW_MD", "EMP_RADIUS_MD");
    check_wrong(NULL, "justify", "EMP_STRETCH", "\"justify\"");
    check_wrong(NULL, "w", "EMP_FRACTION(1, 0)", "\"w\"");
    check_wrong(NULL, "w", "EMP_FRACTION(1", "\"w\"");
    check_wrong(NULL, "pad", "EMP_FULL", "\"pad\"");
    check_wrong(NULL, "border_sides", "EMP_SIDE_TOP | left", "\"border_sides\"");
    check_wrong(NULL, "pad.opacity", "1", "no field \"pad.opacity\"");
    check_wrong(NULL, "bg.alpha", "1", "no field \"bg.alpha\"");
    emp_style_t style = {0};
    emp_check(read_number(&style, "pad", 0) == EMP_ERROR_INVALID_ARGUMENT && strstr(error, "EMP_ZERO") != NULL,
              "0 is not set, thus the error names EMP_ZERO");
    emp_check(read_number(&style, "pad", -1) == EMP_ERROR_INVALID_ARGUMENT, "a negative padding is wrong");
    emp_check(read_number(&style, "bg.opacity", 101) == EMP_ERROR_INVALID_ARGUMENT, "an opacity above 100 is wrong");
    emp_check(read_number(&style, "bg.mix", (double)NAN) == EMP_ERROR_INVALID_ARGUMENT, "a mix must be a number");
    emp_check(read_number(&style, "bg", 5) == EMP_ERROR_INVALID_ARGUMENT, "a color is not a number");
}

int main(void)
{
    check_values();
    check_members_and_blocks();
    check_errors();
    return emp_check_exit_code();
}
