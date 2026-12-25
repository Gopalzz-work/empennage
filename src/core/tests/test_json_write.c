/* The JSON writer: the exact text, the limits, and texts that need an escape. */

#include <emp_internal/json.h>
#include <emp_internal/memory.h>
#include <empennage/testkit.h>
#include <math.h>
#include <string.h>

static bool has_text(const emp_json_writer_t *writer, const char *expected)
{
    return emp_json_writer_result(writer) == EMP_OK && writer->text != NULL && strcmp(writer->text, expected) == 0 &&
           writer->length == strlen(expected);
}

static void check_structure(void)
{
    emp_json_writer_t writer = emp_json_writer_open(1000);
    emp_json_write_object(&writer);
    emp_json_write_key(&writer, "list");
    emp_json_write_array(&writer);
    emp_json_write_number(&writer, 1);
    emp_json_write_number(&writer, -2.5);
    emp_json_write_object(&writer);
    emp_json_write_object_end(&writer);
    emp_json_write_array_end(&writer);
    emp_json_write_key(&writer, "yes");
    emp_json_write_bool(&writer, true);
    emp_json_write_key(&writer, "no");
    emp_json_write_bool(&writer, false);
    emp_json_write_key(&writer, "none");
    emp_json_write_null(&writer);
    emp_json_write_key(&writer, "raw");
    emp_json_write_value(&writer, "[7]", 3);
    emp_json_write_object_end(&writer);
    emp_check(has_text(&writer, "{\"list\":[1,-2.5,{}],\"yes\":true,\"no\":false,\"none\":null,\"raw\":[7]}"),
              "the writer puts commas between the items only");
    emp_free(writer.text);
}

static void check_text(const char *text, const char *expected, const char *description)
{
    emp_json_writer_t writer = emp_json_writer_open(1000);
    emp_json_write_text(&writer, text);
    emp_check(has_text(&writer, expected), description);
    emp_free(writer.text);
}

static void check_texts(void)
{
    check_text("a \"b\" \\", "\"a \\\"b\\\" \\\\\"", "quotation marks and backslashes get an escape");
    check_text("1\n2\x01", "\"1\\u000A2\\u0001\"", "control characters get an escape");
    check_text("\xC3\xA9\xE2\x82\xAC", "\"\xC3\xA9\xE2\x82\xAC\"", "correct UTF-8 stays the same");
    check_text("a\xC3", "\"a\xEF\xBF\xBD\"", "a part of a character becomes U+FFFD");
    check_text("\xFFz", "\"\xEF\xBF\xBDz\"", "a wrong byte becomes U+FFFD");
    check_text(NULL, "\"\"", "NULL is an empty text");
}

static void check_round_trip(void)
{
    static const char text[] = "\t\"\\/\xF0\x9F\x98\x80 end";
    emp_json_writer_t writer = emp_json_writer_open(1000);
    emp_json_write_text(&writer, text);
    emp_json_failure_t failure = {0};
    emp_json_t json = emp_json_open(writer.text, writer.length, 0, &failure);
    char copy[64];
    emp_check(emp_json_next(&json) && emp_json_copy_text(&json, json.start, copy, sizeof(copy)) &&
                  strcmp(copy, text) == 0,
              "the reader returns the text of the writer");
    emp_free(writer.text);
}

static void check_numbers(void)
{
    emp_json_writer_t writer = emp_json_writer_open(1000);
    emp_json_write_array(&writer);
    emp_json_write_number(&writer, 4294967295.0);
    emp_json_write_number(&writer, (double)NAN);
    emp_json_write_number(&writer, (double)INFINITY);
    emp_json_write_array_end(&writer);
    emp_check(has_text(&writer, "[4294967295,null,null]"),
              "a large integer is exact, and a number that JSON does not have becomes null");
    emp_free(writer.text);
}

/* The expected texts are the test vectors of RFC 4648. */
static void check_base64(void)
{
    static const char *const expected[] = {"\"\"",         "\"Zg==\"",     "\"Zm8=\"",    "\"Zm9v\"",
                                           "\"Zm9vYg==\"", "\"Zm9vYmE=\"", "\"Zm9vYmFy\""};
    for (size_t size = 0; size < sizeof(expected) / sizeof(expected[0]); size++) {
        emp_json_writer_t writer = emp_json_writer_open(100);
        emp_json_write_base64(&writer, (const uint8_t *)"foobar", size);
        emp_check(has_text(&writer, expected[size]), "base64 is equal to the test vector of RFC 4648");
        emp_free(writer.text);
    }
}

static void check_limit(void)
{
    emp_json_writer_t writer = emp_json_writer_open(5);
    emp_json_write_text(&writer, "abc");
    emp_check(has_text(&writer, "\"abc\""), "a text with exactly the limit is correct");
    emp_json_write_text(&writer, "d");
    emp_check(emp_json_writer_result(&writer) == EMP_ERROR_LIMIT_REACHED, "a longer text is an error");
    emp_check(writer.length <= 5U && writer.text[writer.length] == '\0', "the text keeps its terminator");
    emp_free(writer.text);

    writer = emp_json_writer_open(100000);
    emp_json_write_array(&writer);
    for (int i = 0; i < 10000; i++) {
        emp_json_write_number(&writer, 12345);
    }
    emp_json_write_array_end(&writer);
    emp_check(emp_json_writer_result(&writer) == EMP_OK && writer.length == 60001U, "the memory grows");
    emp_free(writer.text);
}

static bool fail_always(size_t size)
{
    (void)size;
    return true;
}

static void check_no_memory(void)
{
    emp_json_writer_t writer = emp_json_writer_open(100);
    emp_memory_simulate_failure(fail_always);
    emp_json_write_text(&writer, "abc");
    emp_memory_simulate_failure(NULL);
    emp_json_write_text(&writer, "abc");
    emp_check(emp_json_writer_result(&writer) == EMP_ERROR_OUT_OF_MEMORY && writer.length == 0U,
              "the first error stays");
    emp_free(writer.text);
}

int main(void)
{
    check_structure();
    check_texts();
    check_round_trip();
    check_numbers();
    check_base64();
    check_limit();
    check_no_memory();
    return emp_check_exit_code();
}
