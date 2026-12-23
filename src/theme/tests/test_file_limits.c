/* A file at a limit is correct. A file above a limit gives an error. */

#include "parse_text.h"

#include <empennage/limits.h>
#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

static char text[EMP_THEME_FILE_MAX + 2];
static size_t used;

static void begin(void)
{
    used = 0;
}

static void add(const char *part)
{
    const size_t size = strlen(part);
    emp_check(size < sizeof(text) - used, "the text has space for the file");
    (void)memcpy(text + used, part, size + 1U);
    used += size;
}

/* Adds a number between two texts. */
static void add_number(const char *before, size_t number, const char *after)
{
    char part[64];
    (void)snprintf(part, sizeof(part), "%s%u%s", before, (unsigned int)number, after);
    add(part);
}

static void add_bytes(char byte, size_t count)
{
    emp_check(count < sizeof(text) - used, "the text has space for the file");
    (void)memset(text + used, byte, count);
    used += count;
    text[used] = '\0';
}

/* Reads the file and returns the result. line and column are the expected place of an error. */
static bool is_result(emp_result_t expected, uint32_t line, uint32_t column)
{
    emp_theme_t theme = {0};
    emp_theme_error_t error = {0};
    const emp_result_t result = emp_test_parse(text, used, &theme, &error);
    const bool is_correct = result == expected && error.line == line && error.column == column;
    if (!is_correct) {
        (void)printf("result %d, line %u, column %u: %s\n", (int)result, (unsigned int)error.line,
                     (unsigned int)error.column, error.message);
    }
    return is_correct;
}

static void check_file_size(void)
{
    static const char start[] = "{\n\"$extensions\": {\"a\": \"";
    begin();
    add(start);
    add_bytes('x', EMP_THEME_FILE_MAX - strlen(start) - 3U);
    add("\"}}");
    emp_check(used == EMP_THEME_FILE_MAX && is_result(EMP_OK, 0, 0), "a file with 256 KB is correct");
    add(" ");
    /* The first byte that is above the limit. The first line has 2 bytes. */
    emp_check(is_result(EMP_ERROR_LIMIT_REACHED, 2, EMP_THEME_FILE_MAX - 1), "a file with one more byte is too large");
}

static void check_depth(void)
{
    for (size_t depth = 32; depth <= 33U; depth++) {
        begin();
        for (size_t i = 1; i < depth; i++) {
            add("{\"a\":");
        }
        add("{");
        add_bytes('}', depth);
        emp_check(depth == 32U ? is_result(EMP_OK, 0, 0) : is_result(EMP_ERROR_LIMIT_REACHED, 1, 32 * 5 + 1),
                  "a file has 32 levels or fewer");
    }
    begin();
    add("{\"$extensions\":{\"a\":");
    add_bytes('[', 200000);
    emp_check(is_result(EMP_ERROR_LIMIT_REACHED, 1, 20 + 31), "200000 levels are an error");
}

static void check_names(void)
{
    static const size_t sizes[] = {63, 64, 200000};
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        begin();
        add("{\"");
        add_bytes('n', sizes[i]);
        add("\":{}}");
        emp_check(i == 0U ? is_result(EMP_OK, 0, 0) : is_result(EMP_ERROR_LIMIT_REACHED, 1, 2),
                  "a name has 63 bytes or fewer");
    }
    begin();
    add("{\"a\":{\"$value\":\"{");
    add_bytes('n', 253);
    add("}\"}}");
    emp_check(is_result(EMP_ERROR_BAD_FORMAT, 1, 16), "a reference with 255 bytes is not too long");
    begin();
    add("{\"a\":{\"$value\":\"{");
    add_bytes('n', 254);
    add("}\"}}");
    emp_check(is_result(EMP_ERROR_LIMIT_REACHED, 1, 16), "a reference has 255 bytes or fewer");
    begin();
    add("{\"font\":{\"$type\":\"fontFamily\",\"sans\":{\"$value\":\"");
    add_bytes('f', EMP_FONT_FAMILY_MAX);
    add("\"}}}");
    emp_check(is_result(EMP_ERROR_LIMIT_REACHED, 1, 48), "the name of a font family has 47 bytes or fewer");
}

static void check_token_count(void)
{
    for (size_t count = 1024; count <= 1025U; count++) {
        begin();
        add("{\"t0\":{}");
        for (size_t i = 1; i < count; i++) {
            add_number(",\n\"t", i, "\":{}");
        }
        add("}");
        emp_check(count == 1024U ? is_result(EMP_OK, 0, 0) : is_result(EMP_ERROR_LIMIT_REACHED, 1025, 1),
                  "a file has 1024 tokens or fewer");
    }
}

/* Token 0 names token 1, and so on. Without a circle, the last token has a value. */
static void add_chain(size_t references, bool is_circle)
{
    begin();
    add("{\"$type\":\"number\"");
    for (size_t i = 0; i < references; i++) {
        const size_t target = is_circle && i + 1U == references ? 0U : i + 1U;
        add_number(",\n\"t", i, "\":{\"$value\":\"{t");
        add_number("", target, "}\"}");
    }
    if (!is_circle) {
        add_number(",\"t", references, "\":{\"$value\":1}");
    }
    add("}");
}

static void check_chains(void)
{
    add_chain(32, false);
    emp_check(is_result(EMP_OK, 0, 0), "32 references can follow each other");
    add_chain(33, false);
    emp_check(is_result(EMP_ERROR_LIMIT_REACHED, 2, 16), "33 references are too many");
    add_chain(1024, true);
    emp_check(is_result(EMP_ERROR_BAD_FORMAT, 2, 16), "a circle of 1024 references is an error");
}

int main(void)
{
    check_file_size();
    check_depth();
    check_names();
    check_token_count();
    check_chains();
    return emp_check_exit_code();
}
