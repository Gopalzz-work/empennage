/* A wrong theme returns an error, and the old theme stays active. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

static char last_error[EMP_LOG_MESSAGE_MAX];
static lv_obj_t *widget;

static void keep_error(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_ERROR) {
        (void)strncpy(last_error, message, sizeof(last_error) - 1U);
    }
}

static bool is_dark(void)
{
    lv_color32_t card = {0};
    const emp_result_t result = emp_color_resolve((emp_color_t)EMP_CARD, &card);
    const lv_color_t color = lv_obj_get_style_bg_color(widget, LV_PART_MAIN);
    return result == EMP_OK && card.red < 64 && color.red == card.red && color.green == card.green &&
           color.blue == card.blue;
}

/* Tries the theme and expects a message that contains the text. */
static void check_error(const emp_theme_t *theme, emp_result_t error, const char *text)
{
    const emp_tokens_t before = *emp_theme_tokens();
    last_error[0] = '\0';
    const bool is_rejected = emp_theme_set(theme) == error;
    const emp_tokens_t *after = emp_theme_tokens();
    const bool is_equal = after->spacing == before.spacing && after->radius.md == before.radius.md &&
                          after->color.primary.color == before.color.primary.color;
    const bool is_named = strstr(last_error, text) != NULL;
    emp_check(is_rejected && is_equal && is_dark() && is_named, text);
    if (!is_named) {
        emp_check(false, last_error);
    }
}

static void check_wrong(const emp_theme_t *theme, const char *text)
{
    check_error(theme, EMP_ERROR_INVALID_ARGUMENT, text);
}

static void check_colors(void)
{
    static const struct {
        emp_theme_t theme;
        const char *text;
    } cases[] = {
        {{.name = "a", .tokens.color.primary = EMP_RING}, "The theme \"a\" has a wrong value in color.primary."},
        {{.tokens.color.background = {.color = 4}}, "The theme \"without a name\" has a wrong value in color.background."},
        {{.tokens.color.danger_foreground = {.color = EMP_PALETTE_RED + 11}}, "color.danger_foreground"},
        {{.tokens.color.overlay = {.opacity = 50}}, "color.overlay"},
        {{.tokens.color.ring = EMP_BLUE_500, .tokens.color.ring.opacity = 101}, "color.ring"},
        {{.tokens.color.ring = EMP_BLUE_500, .tokens.color.ring.mix = 10}, "color.ring"},
        {{.tokens.color.card = {.mix = 10}}, "color.card"},
        {{.tokens.color.input = EMP_RGB(0x1000000)}, "color.input"},
        {{.tokens.color.border = {.color = EMP_COLOR_ID_WHITE, .rgb = 0xFF}}, "color.border"},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        check_wrong(&cases[i].theme, cases[i].text);
    }
}

static void check_numbers(void)
{
    static const struct {
        emp_theme_t theme;
        const char *text;
    } cases[] = {
        {{.tokens.spacing = -4}, "in spacing. It must be a number from 0 to 10000."},
        {{.tokens.radius.md = -1}, "radius.md"},
        {{.tokens.radius.xl4 = 10001}, "radius.xl4"},
        {{.tokens.text.base.size = EMP_ZERO}, "text.base.size. It must be a number from 1 to 1024."},
        {{.tokens.text.xl9.line_height = -1}, "text.xl9.line_height"},
        {{.tokens.shadow.xs2.offset_x = -10001}, "shadow.xs2.offset_x. It must be a number from -10000 to 10000."},
        {{.tokens.shadow.xl2.blur = -1}, "shadow.xl2.blur"},
        {{.tokens.shadow.md.opacity = 101}, "shadow.md.opacity. It must be a number from 0 to 100."},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        check_wrong(&cases[i].theme, cases[i].text);
    }
    check_wrong(&(emp_theme_t){.tokens.radius.sm = NAN}, "radius.sm");
    check_wrong(&(emp_theme_t){.tokens.shadow.sm.spread = INFINITY}, "shadow.sm.spread");
}

static void check_font(void)
{
    emp_theme_t theme = {.name = "long"};
    (void)memset(theme.tokens.font.serif, 'x', sizeof(theme.tokens.font.serif));
    check_wrong(&theme, "font.serif");
}

static void check_base_themes(void)
{
    static const emp_theme_t wrong_base = {.name = "wrong base", .tokens.spacing = -1};
    static const emp_theme_t child = {.name = "child", .base = &wrong_base, .tokens.spacing = 4};
    check_wrong(&child, "The theme \"wrong base\" has a wrong value in spacing.");

    emp_theme_t themes[100] = {0};
    themes[0].name = "first";
    themes[0].base = &themes[0];
    check_error(&themes[0], EMP_ERROR_LIMIT_REACHED, "make a circle");
    themes[0].base = &themes[1];
    themes[1].base = &themes[2];
    themes[2].base = &themes[1];
    check_error(&themes[0], EMP_ERROR_LIMIT_REACHED, "The theme \"first\"");

    for (size_t i = 0; i < 99; i++) {
        themes[i].base = &themes[i + 1U];
    }
    check_error(&themes[0], EMP_ERROR_LIMIT_REACHED, "more than 16 base themes");
    themes[16].base = NULL;
    themes[16].tokens.spacing = 7;
    emp_check(emp_theme_set(&themes[0]) == EMP_OK && emp_theme_tokens()->spacing == 7.0f, "16 base themes are correct");
}

int main(void)
{
    static const emp_style_t card = {.bg = EMP_CARD};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    emp_log_set(keep_error, NULL);
    widget = lv_obj_create(emp_test_screen());
    emp_check(emp_style_apply(widget, &card) == EMP_OK, "the widget accepts the style");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK && is_dark(), "the dark theme is active");
    check_wrong(NULL, "needs a theme");
    check_colors();
    check_numbers();
    check_font();
    check_base_themes();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
