/* A wrong theme file gives an error with a line and a column, and the theme does not change. */

#include "parse_text.h"

#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

enum { TEXT_MAX = 512 };

typedef struct wrong_file {
    const char *text;    /* The mark @ is at the place of the error. It is not a part of the file. */
    const char *message; /* a part of the message */
} wrong_file_t;

/* Copies the text without its mark, and finds the line and the column of the mark. */
static void remove_mark(const char *marked, char *text, emp_theme_error_t *place)
{
    const size_t size = strcspn(marked, "@");
    emp_check(marked[size] == '@' && strlen(marked) < TEXT_MAX, "the text has a mark");
    *place = (emp_theme_error_t){.line = 1, .column = 1};
    for (size_t i = 0; i < size; i++) {
        place->line += marked[i] == '\n' ? 1U : 0U;
        place->column = marked[i] == '\n' ? 1U : place->column + 1U;
    }
    (void)snprintf(text, TEXT_MAX, "%.*s%s", (int)size, marked, marked + size + strspn(marked + size, "@"));
}

static void check_file(const wrong_file_t *wrong)
{
    char text[TEXT_MAX];
    emp_theme_error_t expected;
    remove_mark(wrong->text, text, &expected);
    emp_theme_t theme = {.name = "old", .tokens.spacing = 7};
    emp_theme_error_t error = {0};
    const emp_result_t result = emp_test_parse(text, strlen(text), &theme, &error);
    const bool is_correct = result == EMP_ERROR_BAD_FORMAT && error.line == expected.line &&
                            error.column == expected.column && strstr(error.message, wrong->message) != NULL &&
                            strcmp(theme.name, "old") == 0 && theme.tokens.spacing == 7.0f;
    if (!is_correct) {
        (void)printf("result %d, line %u, column %u: %s\n", (int)result, (unsigned int)error.line,
                     (unsigned int)error.column, error.message);
    }
    emp_check(is_correct, wrong->text);
}

static void check_files(const wrong_file_t *files, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        check_file(&files[i]);
    }
}

static void check_json(void)
{
    static const wrong_file_t files[] = {
        {"@", "ends too early"},
        {"\n @", "ends too early"},
        {"@[]", "must be one object"},
        {"{\"a\": {}@", "ends too early"},
        {"{\"a\": {}}\n@}", "more text after its end"},
        {"{\n  \"a\": {},\n@}", "A name in quotation marks"},
        {"{\r\n\"a\" @{}}", "A \":\" is missing"},
        {"{\"a\": {} @\"b\": {}}", "A \",\" or a \"}\""},
        {"{\"$extensions\": {\"a\": [1 @2]}}", "A \",\" or a \"]\""},
        {"{\"$extensions\": {\"a\": [1,@]}}", "A value is missing"},
        {"{\"$extensions\": {\"a\": 0@1}}", "cannot start with 0"},
        {"{\"$extensions\": {\"a\": -@}}", "A digit is missing"},
        {"{\"$extensions\": {\"a\": 1.@}}", "A digit is missing"},
        {"{\"$extensions\": {\"a\": 1e+@}}", "A digit is missing"},
        {"{\"$extensions\": {\"a\": @.5}}", "A value is missing"},
        {"{\"$extensions\": {\"a\": @NaN}}", "A value is missing"},
        {"{\"$extensions\": {\"a\": @tru}}", "A value is missing"},
        {"{\"$extensions\": {\"a\": null@x}}", "A \",\" or a \"}\""},
        {"{ @// comment\n}", "A name in quotation marks"},
        {"{@'a': {}}", "A name in quotation marks"},
    };
    check_files(files, sizeof(files) / sizeof(files[0]));
}

static void check_text(void)
{
    static const wrong_file_t files[] = {
        {"{\"$description\": \"a@\nb\"}", "control character"},
        {"{\"$description\": \"a@\\x\"}", "escape is not correct"},
        {"{\"$description\": \"@\\u12G4\"}", "escape is not correct"},
        {"{\"$description\": \"@\\uD83D\"}", "escape is not correct"},
        {"{\"$description\": \"@\\uD83D\\u0041\"}", "escape is not correct"},
        {"{\"$description\": \"@\\uDE00\"}", "escape is not correct"},
        {"{\"a@\\u0000b\": {}}", "U+0000"},
        {"{\"$description\": \"@\xFF\"}", "not correct UTF-8"},
        {"{\"$description\": \"@\x80\"}", "not correct UTF-8"},
        {"{\"$description\": \"@\xC3\"}", "not correct UTF-8"},
        {"{\"$description\": \"@\xC0\xAF\"}", "not correct UTF-8"},
        {"{\"$description\": \"@\xE0\x80\xAF\"}", "not correct UTF-8"},
        {"{\"$description\": \"@\xED\xA0\x80\"}", "not correct UTF-8"},
        {"{\"$description\": \"@\xF0\x80\x80\xAF\"}", "not correct UTF-8"},
        {"{\"$description\": \"@\xF4\x90\x80\x80\"}", "not correct UTF-8"},
        {"@\xFF\xFE{\0}\0", "A value is missing"}, /* UTF-16 */
    };
    check_files(files, sizeof(files) / sizeof(files[0]));
}

static void check_structure(void)
{
    static const wrong_file_t files[] = {
        {"{\"a\": @1}", "must be an object"},
        {"{\"$value\": @1}", "cannot have a $value"},
        {"{@\"a.b\": {}}", "A name cannot contain"},
        {"{@\"{a\": {}}", "A name cannot contain"},
        {"{@\"$sum\": 1}", "no property with this name"},
        {"{\"a\": {}, @\"\\u0061\": {}}", "two times"},
        {"{\"a\": {\"$type\": @\"colour\"}}", "no $type with this name"},
        {"{\"a\": {\"$type\": @1}}", "no $type with this name"},
        {"{\"a\": {\"$type\": \"color\", \"$type\": @\"color\"}}", "only one $type"},
        {"{\"a\": {\"$type\": \"number\", \"$value\": 1, \"$value\": @2}}", "only one $value"},
        {"{\"a\": {\"$value\": 1, @\"b\": {}}}", "A token cannot contain"},
        {"{\"a\": {\"b\": {}, \"$value\": @1}}", "cannot have a $value"},
        {"{@\"a\": {\"$value\": 1}}", "has no $type"},
        {"{\"a\": {@\"$root\": {}}}", "$root must be a token"},
        {"{\"a\": {\"$description\": @1}}", "wrong kind"},
        {"{\"a\": {\"$deprecated\": @null}}", "wrong kind"},
        {"{\"a\": {\"$extensions\": @[]}}", "wrong kind"},
        {"{\"a\": {}, \"b\": {@\"$extends\": \"{a}\"}}", "does not support $extends"},
        {"{\"a\": {}, \"b\": {@\"$ref\": \"#/a\"}}", "does not support $extends and $ref"},
    };
    check_files(files, sizeof(files) / sizeof(files[0]));
}

static void check_references(void)
{
    static const wrong_file_t files[] = {
        {"{\"a\": {\"$value\": @\"{b}\"}}", "no token with the name"},
        {"{\"a\": {\"$value\": @\"{a.b}\"}}", "no token with the name"},
        {"{\"a\": {\"$value\": @\"{}\"}}", "no token with the name"},
        {"{\"a\": {\"$value\": @\"{b\"}, \"b\": {}}", "must have the form"},
        {"{\"a\": {\"$value\": @\"{b} \"}, \"b\": {}}", "must have the form"},
        {"{\"a\": {\"$value\": @\"{b}{b}\"}, \"b\": {}}", "must have the form"},
        {"{\"a\": {\"$value\": @\"{b}\"}, \"b\": {}}", "names a group"},
        {"{\"a\": {\"$value\": @\"{b}\", \"$type\": \"color\"}, \"b\": {\"$type\": \"number\", \"$value\": 1}}",
         "a different $type"},
        {"{\"a\": {\"$value\": @\"{a}\"}}", "circle"},
        {"{\"a\": {\"$type\": \"color\",\n \"b\": {\"$value\": @\"{a.c}\"},\n \"c\": {\"$value\": \"{a.d}\"},\n"
         " \"d\": {\"$value\": \"{a.b}\"}}}", "circle"},
        /* The first token is not a part of the circle. */
        {"{\"a\": {\"$value\": \"{b}\"},\n\"b\": {\"$value\": @\"{c}\"},\n\"c\": {\"$value\": \"{b}\"}}", "circle"},
    };
    check_files(files, sizeof(files) / sizeof(files[0]));
}

/* The text of each case is the value of the color. */
static void check_colors(void)
{
    static const wrong_file_t cases[] = {
        {"@\"#ff0000\"", "must be an object"},
        {"@[1, 0, 0]", "must be an object"},
        {"@{}", "needs a colorSpace and components"},
        {"@{\"components\": [1, 0, 0]}", "needs a colorSpace and components"},
        {"@{\"colorSpace\": \"srgb\"}", "needs a colorSpace and components"},
        {"{\"colorSpace\": @\"display-p3\", \"components\": [1, 0, 0], \"hex\": \"#ff0000\"}", "color space"},
        {"{\"colorSpace\": @\"lab\", \"components\": [50, 0, 0]}", "Use srgb, srgb-linear, hsl, oklab or oklch"},
        {"{\"colorSpace\": @\"sRGB\", \"components\": [1, 0, 0]}", "color space"},
        {"{\"colorSpace\": @1, \"components\": [1, 0, 0]}", "color space"},
        {"{\"colorSpace\": \"srgb\", \"components\": [1, 0@]}", "needs 3 components"},
        {"{\"colorSpace\": \"srgb\", \"components\": [1, 0, 0, @1]}", "not more"},
        {"{\"colorSpace\": \"srgb\", \"components\": [1, @\"non\", 0]}", "needs 3 components"},
        {"{\"colorSpace\": \"srgb\", \"components\": @\"red\"}", "must be an array"},
        {"{\"colorSpace\": \"srgb\", \"components\": [1, 0, @255]}", "color space srgb must be from 0 to 1."},
        {"{\"components\": [0.6, 0.1, @-1], \"colorSpace\": \"oklch\"}", "color space oklch must be from 0 to 360"},
        {"{\"components\": [0.6, @1e400, 0], \"colorSpace\": \"oklch\"}", "from 0 to 1."},
        {"{\"components\": [1, 0, 0], \"colorSpace\": \"srgb\", \"alpha\": @1.1}", "alpha"},
        {"{\"components\": [1, 0, 0], \"alpha\": @\"none\"}", "alpha"},
        {"{\"hex\": @1}", "hex"},
        {"{@\"alfa\": 1}", "no part with this name"},
        {"{\"alpha\": 1, @\"alpha\": 0}", "two times"},
        {"{@\"$ref\": \"#/a\"}", "does not support $extends and $ref"},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        char text[256];
        (void)snprintf(text, sizeof(text), "{\"color\": {\"$type\": \"color\", \"ring\": {\"$value\": %s}}}",
                       cases[i].text);
        check_file(&(wrong_file_t){text, cases[i].message});
    }
}

static void check_lengths(void)
{
#define LENGTH(text) "{\"radius\": {\"$type\": \"dimension\", \"md\": {\"$value\": " text "}}}"
    static const wrong_file_t files[] = {
        {LENGTH("@4"), "must be an object"},
        {LENGTH("@{\"value\": 4}"), "needs a value and a unit"},
        {LENGTH("{\"value\": @\"4\", \"unit\": \"px\"}"), "must be a number"},
        {LENGTH("{\"value\": 4, \"unit\": @\"em\"}"), "\"px\" or \"rem\""},
        {LENGTH("{\"value\": 4, \"unit\": @\"pixels\"}"), "\"px\" or \"rem\""},
        {LENGTH("{\"value\": @-4, \"unit\": \"px\"}"), "must be from 0 to 10000 pixels"},
        {LENGTH("{\"unit\": \"rem\", \"value\": @626}"), "must be from 0 to 10000 pixels"},
        {LENGTH("{\"value\": @1e999, \"unit\": \"px\"}"), "must be from 0 to 10000 pixels"},
        {"{\"text\": {\"$type\": \"dimension\", \"xs\": {\"size\": {\"$value\": {\"value\": @0, \"unit\": \"px\"}}}}}",
         "must be from 1 to 1024 pixels"},
        {"{\"radius\": {\"$type\": \"number\", \"md\": {\"$value\": @4}}}", "must be \"dimension\""},
        {"{\"text\": {\"$type\": \"typography\", @\"xs\": {\"$value\": {}}}}", "no token with this name"},
    };
#undef LENGTH
    check_files(files, sizeof(files) / sizeof(files[0]));
}

static void check_shadows_and_fonts(void)
{
#define SHADOW(text) "{\"shadow\": {\"$type\": \"shadow\", \"md\": {\"$value\": " text "}}}"
#define BLACK "{\"colorSpace\": \"srgb\", \"components\": [0, 0, 0]}"
#define FONT(text) "{\"font\": {\"$type\": \"fontFamily\", \"sans\": {\"$value\": " text "}}}"
    static const wrong_file_t files[] = {
        {SHADOW("@[]"), "must be one object"},
        {SHADOW("@{\"color\": " BLACK "}"), "needs color, offsetX"},
        {SHADOW("{\"color\": @{\"colorSpace\": \"srgb\", \"components\": [0, 0, 1]}}"), "must be black"},
        {SHADOW("{\"color\": @\"{none}\"}"), "no token with the name"},
        {SHADOW("{\"color\": @\"{shadow.md}\"}"), "must be \"color\""},
        {SHADOW("{\"inset\": @true}"), "inside a widget"},
        {SHADOW("{\"blur\": {\"value\": @-1, \"unit\": \"px\"}}"), "must be from 0 to 10000 pixels"},
        {FONT("[@]"), "must be a name or an array of names"},
        {FONT("[\"A\", @1]"), "must be a name or an array of names"},
        {FONT("[@\"{font.mono}\"]"), "a reference in an array"},
        {FONT("@\"\""), "is empty"},
    };
#undef SHADOW
#undef BLACK
#undef FONT
    check_files(files, sizeof(files) / sizeof(files[0]));
}

static void check_names(void)
{
    static const wrong_file_t files[] = {
        {"{\"color\": {\"$type\": \"color\", @\"primry\": {\"$value\": {}}}}", "no token with this name"},
        {"{\"color\": {\"$type\": \"color\", \"blue\": {@\"500\": {\"$value\": {}}}}}", "different group"},
        {"{\"spacing\": {\"$type\": \"dimension\", @\"sm\": {\"$value\": {}}}}", "different group"},
        {"{\"shadow\": {\"$type\": \"dimension\", \"md\": {@\"blur\": {\"$value\": {}}}}}", "different group"},
        {"{@\"font\": {\"$type\": \"fontFamily\", \"$value\": \"A\"}}", "no token with this name"},
    };
    check_files(files, sizeof(files) / sizeof(files[0]));
}

static void check_wrong_calls(void)
{
    emp_theme_t theme = {0};
    emp_theme_error_t error = {.line = 9, .column = 9, .message = "old"};
    emp_check(emp_theme_parse(NULL, 0, &theme, &error) == EMP_ERROR_INVALID_ARGUMENT && error.line == 0U,
              "the text cannot be NULL");
    emp_check(emp_theme_parse("{}", 2, NULL, NULL) == EMP_ERROR_INVALID_ARGUMENT, "the theme cannot be NULL");
    emp_check(emp_test_parse("{", 1, &theme, NULL) == EMP_ERROR_BAD_FORMAT, "the place for the error can be NULL");
}

int main(void)
{
    check_json();
    check_text();
    check_structure();
    check_references();
    check_colors();
    check_lengths();
    check_shadows_and_fonts();
    check_names();
    check_wrong_calls();
    return emp_check_exit_code();
}
