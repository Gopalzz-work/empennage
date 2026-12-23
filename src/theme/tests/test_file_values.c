/* A correct theme file sets the values that it contains. */

#include "parse_text.h"

#include <empennage/style.h>
#include <empennage/testkit.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Reads the text into a new theme. An error is a failed check. */
static emp_tokens_t read_tokens(const char *text)
{
    emp_theme_t theme = {0};
    emp_theme_error_t error = {0};
    if (emp_test_parse(text, strlen(text), &theme, &error) != EMP_OK) {
        (void)printf("%s\nline %u, column %u: %s\n", text, (unsigned int)error.line, (unsigned int)error.column,
                     error.message);
        emp_check(false, "the reader accepts the file");
    }
    return theme.tokens;
}

static bool is_rgb(emp_color_t color, uint32_t rgb, uint32_t opacity)
{
    return color.color == EMP_COLOR_ID_RGB && color.rgb == rgb && color.opacity == opacity;
}

static void check_all_kinds(void)
{
    const emp_tokens_t tokens = read_tokens(
        "{\n"
        "  \"color\": {\n"
        "    \"$type\": \"color\",\n"
        "    \"card_foreground\": {\"$value\": {\"colorSpace\": \"srgb\", \"components\": [0.2, 0.4, 0.6]}}\n"
        "  },\n"
        "  \"spacing\": {\"$type\": \"dimension\", \"$value\": {\"value\": 5, \"unit\": \"px\"}},\n"
        "  \"radius\": {\"$type\": \"dimension\", \"xl2\": {\"$value\": {\"value\": 1.5, \"unit\": \"rem\"}}},\n"
        "  \"text\": {\"$type\": \"dimension\", \"base\": {\n"
        "    \"size\": {\"$value\": {\"value\": 15, \"unit\": \"px\"}},\n"
        "    \"line_height\": {\"$value\": {\"unit\": \"px\", \"value\": 2.25e1}}}},\n"
        "  \"shadow\": {\"md\": {\"$type\": \"shadow\", \"$value\": {\n"
        "    \"color\": {\"colorSpace\": \"srgb\", \"components\": [0, 0, 0], \"alpha\": 0.25},\n"
        "    \"offsetX\": {\"value\": -1, \"unit\": \"px\"}, \"offsetY\": {\"value\": 4, \"unit\": \"px\"},\n"
        "    \"blur\": {\"value\": 0.5, \"unit\": \"rem\"}, \"spread\": {\"value\": 0, \"unit\": \"px\"},\n"
        "    \"inset\": false}}},\n"
        "  \"font\": {\"$type\": \"fontFamily\", \"sans\": {\"$value\": \"Brand Sans\"},\n"
        "    \"mono\": {\"$value\": [\"Brand Mono\", \"monospace\"]}}\n"
        "}\n");
    emp_check(is_rgb(tokens.color.card_foreground, 0x336699, 0), "a color has its value");
    emp_check(tokens.color.card.color == 0U, "a color that the file does not have is not set");
    emp_check(tokens.spacing == 5.0f && tokens.radius.xl2 == 24.0f && tokens.radius.xl == 0.0f,
              "a length has its value");
    emp_check(tokens.text.base.size == 15.0f && tokens.text.base.line_height == 22.5f, "a text size has its values");
    const emp_shadow_values_t shadow = tokens.shadow.md;
    emp_check(shadow.offset_x == -1.0f && shadow.offset_y == 4.0f && shadow.blur == 8.0f && shadow.spread == EMP_ZERO &&
                  shadow.opacity == 25.0f,
              "a shadow has its values");
    emp_check(strcmp(tokens.font.sans, "Brand Sans") == 0 && strcmp(tokens.font.mono, "Brand Mono") == 0 &&
                  tokens.font.serif[0] == '\0',
              "a font has its name");
}

/* The expected values are the published values of Tailwind CSS and of CSS Color 4, not results of the reader. */
static void check_color_spaces(void)
{
    static const struct {
        const char *value;
        uint32_t rgb;
    } cases[] = {
        {"\"srgb\", \"components\": [1, 0.5, 0]", 0xFF8000},
        {"\"srgb-linear\", \"components\": [1, 0.5, 0]", 0xFFBC00},
        {"\"hsl\", \"components\": [210, 50, 40]", 0x336699},
        {"\"hsl\", \"components\": [0, 100, 50]", 0xFF0000},
        {"\"hsl\", \"components\": [\"none\", 0, 100]", 0xFFFFFF},
        {"\"hsl\", \"components\": [300, 100, 25.1]", 0x800080},
        {"\"oklab\", \"components\": [0.62796, 0.22486, 0.12585]", 0xFF0000},
        {"\"oklch\", \"components\": [0, 0, 0]", 0x000000},
        {"\"oklch\", \"components\": [1, 0, \"none\"]", 0xFFFFFF},
        {"\"oklch\", \"components\": [0.637, 0.237, 25.331]", 0xFB2C36},  /* red-500 */
        {"\"oklch\", \"components\": [0.623, 0.214, 259.815]", 0x2B7FFF}, /* blue-500 */
        {"\"oklch\", \"components\": [0.985, 0, 0]", 0xFAFAFA},           /* neutral-50 */
        {"\"oklch\", \"components\": [0.505, 0.213, 27.518]", 0xC10007},  /* red-700, outside sRGB */
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        char text[256];
        (void)snprintf(text, sizeof(text),
                       "{\"color\": {\"ring\": {\"$type\": \"color\", \"$value\": "
                       "{\"colorSpace\": %s, \"hex\": \"#123456\"}}}}",
                       cases[i].value);
        emp_check(is_rgb(read_tokens(text).color.ring, cases[i].rgb, 0), cases[i].value);
    }
}

static emp_color_t color_with_alpha(const char *alpha)
{
    char text[256];
    (void)snprintf(text, sizeof(text),
                   "{\"color\":{\"ring\":{\"$type\":\"color\",\"$value\":"
                   "{\"alpha\":%s,\"components\":[1,1,1],\"colorSpace\":\"srgb\"}}}}",
                   alpha);
    return read_tokens(text).color.ring;
}

static void check_alpha(void)
{
    emp_check(is_rgb(color_with_alpha("0.5"), 0xFFFFFF, 50), "alpha is the opacity");
    emp_check(is_rgb(color_with_alpha("0.075"), 0xFFFFFF, 8), "the opacity is a full number of percent");
    emp_check(is_rgb(color_with_alpha("1.0"), 0xFFFFFF, 0), "an alpha of 1 is the default");
    emp_check(color_with_alpha("0").color == EMP_COLOR_ID_TRANSPARENT, "an alpha of 0 is transparent");
}

static void check_numbers(void)
{
    static const struct {
        const char *number;
        float value;
    } cases[] = {
        {"0", EMP_ZERO},
        {"-0", EMP_ZERO},
        {"0.0", EMP_ZERO},
        {"1e-60", EMP_ZERO},
        {"0e999", EMP_ZERO},
        {"0.1", 0.1f},
        {"4", 4.0f},
        {"1E+2", 100.0f},
        {"1250e-2", 12.5f},
        {"3.14159265358979323846264338327950288", 3.14159265f},
        {"100000000000000000000000000000e-28", 10.0f},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        char text[256];
        (void)snprintf(text, sizeof(text),
                       "{\"spacing\": {\"$type\": \"dimension\", \"$value\": {\"value\": %s, \"unit\": \"px\"}}}",
                       cases[i].number);
        emp_check(read_tokens(text).spacing == cases[i].value, cases[i].number);
    }
}

static void check_references(void)
{
    const emp_tokens_t tokens = read_tokens(
        "{\"color\": {\"$type\": \"dimension\","
        "  \"ring\": {\"$value\": \"{color.primary.$root}\"},"
        "  \"border\": {\"$type\": \"color\", \"$value\": \"{color.ring}\"},"
        "  \"primary\": {\"$root\": {\"$value\": \"{my palette.deep.b\\u006cue}\"}}},"
        " \"my palette\": {\"$type\": \"color\", \"$description\": \"Our \\\"own\\\" colors\","
        "  \"deep\": {\"\\u0062lue\": {\"$value\": {\"colorSpace\": \"srgb\", \"components\": [0, 0, 1]}}}},"
        " \"soft\": {\"$type\": \"color\","
        "  \"$value\": {\"colorSpace\": \"srgb\", \"components\": [0, 0, 0], \"alpha\": 0.1}},"
        " \"\xC3\xA9\": {\"$type\": \"dimension\", \"$value\": {\"value\": 3, \"unit\": \"px\"}},"
        " \"shadow\": {\"$type\": \"shadow\", \"sm\": {\"$value\": {\"color\": \"{soft}\", \"offsetX\": \"{\\u00e9}\","
        "  \"offsetY\": \"{\xC3\xA9}\", \"blur\": \"{\xC3\xA9}\", \"spread\": \"{\xC3\xA9}\"}},"
        "  \"xs\": {\"$value\": \"{shadow.sm}\"}},"
        " \"font\": {\"serif\": {\"$value\": \"{font.sans}\"},"
        "  \"sans\": {\"$type\": \"fontFamily\", \"$value\": \"A\"}}}");
    emp_check(is_rgb(tokens.color.primary, 0x0000FF, 0) && is_rgb(tokens.color.ring, 0x0000FF, 0) &&
                  is_rgb(tokens.color.border, 0x0000FF, 0),
              "a chain of references gives the value of its last token");
    const emp_shadow_values_t shadow = tokens.shadow.sm;
    emp_check(shadow.offset_x == 3.0f && shadow.blur == 3.0f && fabsf(shadow.opacity - 10.0f) < 0.0001f,
              "the parts of a shadow can be references");
    emp_check(tokens.shadow.xs.spread == 3.0f, "a shadow can be a reference");
    emp_check(strcmp(tokens.font.serif, "A") == 0, "a font can be a reference");
}

static void check_other_content(void)
{
    const emp_tokens_t tokens = read_tokens(
        "\xEF\xBB\xBF{\r\n"
        "\t\"$description\": \"Both \\uD83D\\uDE00 and \xF0\x9F\x98\x80\", \"$deprecated\": false,\r\n"
        "\"$extensions\": {\"org.example\": [1, {\"$value\": null, \"$ref\": \"#\"}, true, \"\\/\"]},"
        "\"empty\": {},"
        "\"motion\": {\"$type\": \"duration\", \"fast\": {\"$value\": {\"value\": 100, \"unit\": \"ms\"}}},"
        "\"wide\": {\"$type\": \"color\", \"$value\": {\"colorSpace\": \"display-p3\", \"components\": [1, 0, 0]}},"
        "\"spacing\": {\"$deprecated\": \"why\", \"$type\": \"dimension\","
        " \"$value\": {\"value\": 6, \"unit\": \"px\"}}}");
    emp_check(tokens.spacing == 6.0f, "the reader ignores tokens that the theme does not use");
    (void)read_tokens("{}");
}

static void check_theme(void)
{
    static const char text[] =
        "{\"spacing\": {\"$type\": \"dimension\", \"$value\": {\"value\": 6, \"unit\": \"px\"}}}";
    emp_theme_t theme = {.name = "brand", .base = &emp_theme_dark, .tokens = {.spacing = 1, .radius.md = 9}};
    emp_check(emp_test_parse(text, strlen(text), &theme, NULL) == EMP_OK, "the place for the error can be NULL");
    emp_check(strcmp(theme.name, "brand") == 0 && theme.base == &emp_theme_dark, "the name and the base stay the same");
    emp_check(theme.tokens.spacing == 6.0f && theme.tokens.radius.md == 0.0f, "the file replaces all values");
}

int main(void)
{
    check_all_kinds();
    check_color_spaces();
    check_alpha();
    check_numbers();
    check_references();
    check_other_content();
    check_theme();
    return emp_check_exit_code();
}
