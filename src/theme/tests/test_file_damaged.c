/* The reader accepts each sequence of bytes. It returns an error, but it never reads outside the text, hangs or changes
 * the theme. The sanitizer builds find wrong memory accesses. */

#include "parse_text.h"

#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

/* It has each kind of value that the reader knows. The last byte is the end of the object. */
static const char good_file[] =
    "{\"$description\": \"\\uD83D\\uDE00 \xF0\x9F\x98\x80\", \"$extensions\": {\"a\": [1, [true, null], {}]},\n"
    "\"palette\": {\"$type\": \"color\",\n"
    "  \"blue\": {\"$value\": {\"colorSpace\": \"oklch\", \"components\": [0.546, 0.245, 262.881], \"alpha\": 0.5}},\n"
    "  \"red\": {\"$value\": {\"colorSpace\": \"hsl\", \"components\": [\"none\", 1e2, 5.0E+1],\n"
    "    \"hex\": \"#ff0000\"}}},\n"
    "\"color\": {\"primary\": {\"$root\": {\"$value\": \"{palette.blue}\"}},\n"
    "  \"ring\": {\"$type\": \"color\", \"$value\": \"{color.primary.$root}\"},\n"
    "  \"danger\": {\"$value\": \"{palette.red}\"}},\n"
    "\"spacing\": {\"$type\": \"dimension\", \"$value\": {\"value\": 0.25, \"unit\": \"rem\"}},\n"
    "\"shadow\": {\"$type\": \"shadow\", \"md\": {\"$value\": {\n"
    "  \"color\": {\"colorSpace\": \"srgb\", \"components\": [0, 0, 0]},\n"
    "  \"offsetX\": \"{spacing}\", \"offsetY\": {\"value\": -1, \"unit\": \"px\"}, \"blur\": \"{spacing}\",\n"
    "  \"spread\": \"{spacing}\", \"inset\": false}}},\n"
    "\"font\": {\"$type\": \"fontFamily\", \"sans\": {\"$value\": [\"Inter\", \"Arial\"]}}}";

enum { GOOD_SIZE = sizeof(good_file) - 1 };

static const emp_theme_t old_theme = {.name = "old", .tokens.spacing = 7, .tokens.font.sans = "Old"};

/* Returns the result. After an error, the theme must be the old one, and the error must have a place in the text. */
static emp_result_t parse(const char *text, size_t length)
{
    emp_theme_t theme = old_theme;
    emp_theme_error_t error = {0};
    const emp_result_t result = emp_test_parse(text, length, &theme, &error);
    if (result == EMP_OK) {
        return result;
    }
    size_t line_count = 1;
    for (size_t i = 0; i < length; i++) {
        line_count += text[i] == '\n' ? 1U : 0U;
    }
    const bool is_placed = error.line >= 1U && error.line <= line_count && error.column >= 1U &&
                           error.column <= length + 1U && error.message[0] != '\0';
    if (!is_placed || memcmp(&theme, &old_theme, sizeof(theme)) != 0) {
        emp_check(false, "a wrong file gives an error with a place, and the theme does not change");
    }
    return result;
}

static void check_missing_ends(void)
{
    emp_check(parse(good_file, GOOD_SIZE) == EMP_OK, "the full file is correct");
    size_t errors = 0;
    for (size_t length = 0; length < GOOD_SIZE; length++) {
        errors += parse(good_file, length) == EMP_ERROR_BAD_FORMAT ? 1U : 0U;
    }
    emp_check(errors == GOOD_SIZE, "a file without its end is always an error");
}

static void check_changed_bytes(void)
{
    static const char bytes[] = {'\0', '\n', ' ', '"', '\\', '{', '}', '[', ']',    ',',
                                 ':',  '.',  '$', '-', '9',  'e', 'u', '\xC3', '\xFF'};
    size_t errors = 0;
    for (size_t at = 0; at < GOOD_SIZE; at++) {
        for (size_t i = 0; i < sizeof(bytes); i++) {
            char text[GOOD_SIZE];
            (void)memcpy(text, good_file, GOOD_SIZE);
            text[at] = bytes[i];
            errors += parse(text, GOOD_SIZE) != EMP_OK ? 1U : 0U;
            (void)memmove(text + at, text + at + 1, GOOD_SIZE - at - 1U);
            errors += parse(text, GOOD_SIZE - 1U) != EMP_OK ? 1U : 0U;
        }
    }
    emp_check(errors > GOOD_SIZE, "most changes of a byte are an error");
}

/* The same numbers in each run (xorshift32) */
static uint32_t next_random(uint32_t *state)
{
    *state ^= *state << 13U;
    *state ^= *state >> 17U;
    *state ^= *state << 5U;
    return *state;
}

static void check_random_files(void)
{
    enum { FILE_COUNT = 40000, SIZE_MAX_RANDOM = 400 };
    static const char *const parts[] = {
        "{", "}", "[", "]", ",", ":", "\"", "\\", "\\u", "0", "-1", "1e9", "true", "null", "\n", "\xC3", "\xF0\x9F",
        "{\"", "\"}", "\":{\"", "\"a\"", "\"{a}\"", "\"$value\"", "\"$type\"", "\"$root\"", "\"color\"", "\"shadow\"",
        "\"dimension\"",
    };
    uint32_t state = 34;
    size_t errors = 0;
    for (size_t i = 0; i < FILE_COUNT; i++) {
        char text[SIZE_MAX_RANDOM + 16];
        const size_t size = next_random(&state) % SIZE_MAX_RANDOM;
        size_t used = 0;
        while (used < size) {
            if (i % 2U == 0U) {
                text[used++] = (char)(unsigned char)(next_random(&state) >> 24U);
                continue;
            }
            const char *part = parts[next_random(&state) % (sizeof(parts) / sizeof(parts[0]))];
            (void)memcpy(text + used, part, strlen(part));
            used += strlen(part);
        }
        errors += parse(text, used) != EMP_OK ? 1U : 0U;
    }
    emp_check(errors > FILE_COUNT - FILE_COUNT / 10, "random bytes are not a theme file");
}

int main(void)
{
    check_missing_ends();
    check_changed_bytes();
    check_random_files();
    return emp_check_exit_code();
}
