/* The default themes obey WCAG 2.2 level AA: 4.5 to 1 for text, and 3 to 1 for a focus ring and an input border. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>

#define TEXT_LIMIT 4.5     /* success criterion 1.4.3 */
#define NON_TEXT_LIMIT 3.0 /* success criterion 1.4.11 */

typedef struct color_pair {
    const char *name;
    emp_color_t color;
    emp_color_t background;
} color_pair_t;

static const color_pair_t text_pairs[] = {
    {"foreground on background", EMP_FOREGROUND, EMP_BACKGROUND},
    {"card_foreground on card", EMP_CARD_FOREGROUND, EMP_CARD},
    {"popover_foreground on popover", EMP_POPOVER_FOREGROUND, EMP_POPOVER},
    {"primary_foreground on primary", EMP_PRIMARY_FOREGROUND, EMP_PRIMARY},
    {"secondary_foreground on secondary", EMP_SECONDARY_FOREGROUND, EMP_SECONDARY},
    {"muted_foreground on muted", EMP_MUTED_FOREGROUND, EMP_MUTED},
    {"accent_foreground on accent", EMP_ACCENT_FOREGROUND, EMP_ACCENT},
    {"danger_foreground on danger", EMP_DANGER_FOREGROUND, EMP_DANGER},
    /* The hover and pressed colors of the components. The foreground color changes the area, but not its text. */
    {"primary_foreground on primary, hover", EMP_PRIMARY_FOREGROUND, {.color = EMP_COLOR_ID_PRIMARY, .mix = 15}},
    {"primary_foreground on primary, pressed", EMP_PRIMARY_FOREGROUND, {.color = EMP_COLOR_ID_PRIMARY, .mix = 30}},
    {"danger_foreground on danger, hover", EMP_DANGER_FOREGROUND, {.color = EMP_COLOR_ID_DANGER, .mix = 15}},
    {"danger_foreground on danger, pressed", EMP_DANGER_FOREGROUND, {.color = EMP_COLOR_ID_DANGER, .mix = 30}},
    {"secondary_foreground on secondary, hover", EMP_SECONDARY_FOREGROUND,
     {.color = EMP_COLOR_ID_SECONDARY, .mix = 10}},
    {"secondary_foreground on secondary, pressed", EMP_SECONDARY_FOREGROUND,
     {.color = EMP_COLOR_ID_SECONDARY, .mix = 20}},
    {"accent_foreground on accent, hover", EMP_ACCENT_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 5}},
    {"accent_foreground on accent, pressed", EMP_ACCENT_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 15}},
    /* Less important text is also on the window and its areas. */
    {"muted_foreground on background", EMP_MUTED_FOREGROUND, EMP_BACKGROUND},
    {"muted_foreground on card", EMP_MUTED_FOREGROUND, EMP_CARD},
    {"muted_foreground on popover", EMP_MUTED_FOREGROUND, EMP_POPOVER},
    {"muted_foreground on accent, hover", EMP_MUTED_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 5}},
    {"foreground on muted", EMP_FOREGROUND, EMP_MUTED},
    /* Selected text keeps its color. */
    {"foreground on selection", EMP_FOREGROUND, EMP_SELECTION},
    /* The rows of a table */
    {"foreground on accent, hover", EMP_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 5}},
    {"foreground on accent, pressed", EMP_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 15}},
    /* The open list of a select */
    {"popover_foreground on accent, hover", EMP_POPOVER_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 5}},
    {"popover_foreground on accent, pressed", EMP_POPOVER_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 15}},
    {"foreground on selection, hover", EMP_FOREGROUND, {.color = EMP_COLOR_ID_SELECTION, .mix = 5}},
    {"foreground on selection, pressed", EMP_FOREGROUND, {.color = EMP_COLOR_ID_SELECTION, .mix = 15}},
    /* An error message is text. */
    {"danger on background", EMP_DANGER, EMP_BACKGROUND},
    {"danger on card", EMP_DANGER, EMP_CARD},
    {"danger on popover", EMP_DANGER, EMP_POPOVER},
};

static const color_pair_t non_text_pairs[] = {
    {"ring on background", EMP_RING, EMP_BACKGROUND},
    {"ring on card", EMP_RING, EMP_CARD},
    {"ring on popover", EMP_RING, EMP_POPOVER},
    {"input on background", EMP_INPUT, EMP_BACKGROUND},
    {"input on card", EMP_INPUT, EMP_CARD},
    {"input on popover", EMP_INPUT, EMP_POPOVER},
    /* The area of a checkbox and a switch that are on */
    {"primary on background", EMP_PRIMARY, EMP_BACKGROUND},
    {"primary on card", EMP_PRIMARY, EMP_CARD},
    {"primary on popover", EMP_PRIMARY, EMP_POPOVER},
    /* The knob of a switch that is off */
    {"muted_foreground on accent, hover", EMP_MUTED_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 5}},
    {"muted_foreground on accent, pressed", EMP_MUTED_FOREGROUND, {.color = EMP_COLOR_ID_ACCENT, .mix = 15}},
};

/* --- The formula of WCAG 2.2 --- */

static double linear(uint8_t channel)
{
    const double value = channel / 255.0;
    return value <= 0.04045 ? value / 12.92 : pow((value + 0.055) / 1.055, 2.4);
}

static double luminance(lv_color32_t color)
{
    return 0.2126 * linear(color.red) + 0.7152 * linear(color.green) + 0.0722 * linear(color.blue);
}

static double contrast(lv_color32_t first, lv_color32_t second)
{
    const double lighter = fmax(luminance(first), luminance(second));
    const double darker = fmin(luminance(first), luminance(second));
    return (lighter + 0.05) / (darker + 0.05);
}

/* Worked examples of the formula. #767676 is the lightest gray that passes on white. */
static void check_formula(void)
{
    const lv_color32_t white = {.red = 255, .green = 255, .blue = 255, .alpha = 255};
    const lv_color32_t black = {.alpha = 255};
    const lv_color32_t red = {.red = 255, .alpha = 255};
    const lv_color32_t passes = {.red = 0x76, .green = 0x76, .blue = 0x76, .alpha = 255};
    const lv_color32_t fails = {.red = 0x77, .green = 0x77, .blue = 0x77, .alpha = 255};
    emp_check(fabs(contrast(white, black) - 21.0) < 0.001, "black on white is 21 to 1");
    emp_check(fabs(contrast(red, white) - 3.998) < 0.001, "red on white is 3.998 to 1");
    emp_check(contrast(passes, white) >= TEXT_LIMIT && contrast(fails, white) < TEXT_LIMIT,
              "the limit is between #767676 and #777777");
}

/* --- The themes --- */

static void check_pairs(const char *theme, const color_pair_t *pairs, size_t count, double limit)
{
    for (size_t i = 0; i < count; i++) {
        lv_color32_t color = {0};
        lv_color32_t background = {0};
        emp_check(emp_color_resolve(pairs[i].color, &color) == EMP_OK &&
                      emp_color_resolve(pairs[i].background, &background) == EMP_OK,
                  "the active theme has both colors");
        const double ratio = contrast(color, background);
        char text[128];
        (void)snprintf(text, sizeof(text), "%s theme: %s is %.3f to 1, and the limit is %.1f to 1", theme,
                       pairs[i].name, ratio, limit);
        (void)printf("%s\n", text);
        /* The formula has no transparent colors. */
        emp_check(ratio >= limit && color.alpha == 255U && background.alpha == 255U, text);
    }
}

static void check_theme(const char *name, const emp_theme_t *theme)
{
    emp_check(emp_theme_set(theme) == EMP_OK, "the app accepts the theme");
    check_pairs(name, text_pairs, sizeof(text_pairs) / sizeof(text_pairs[0]), TEXT_LIMIT);
    check_pairs(name, non_text_pairs, sizeof(non_text_pairs) / sizeof(non_text_pairs[0]), NON_TEXT_LIMIT);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 32, .height = 32}) == EMP_OK, "the test app starts");
    check_formula();
    check_theme("light", &emp_theme_light);
    check_theme("dark", &emp_theme_dark);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
