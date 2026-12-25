/* The JSON reader gets random text. It must end and not read outside of the text. If the text is correct, the writer
 * writes each string again, and the reader must return the same string. */

#include <emp_internal/json.h>
#include <emp_internal/memory.h>
#include <stdlib.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

static void check_string(const char *text)
{
    emp_json_writer_t writer = emp_json_writer_open(100000);
    emp_json_write_text(&writer, text);
    if (emp_json_writer_result(&writer) != EMP_OK) {
        abort();
    }
    emp_json_failure_t failure = {0};
    emp_json_t json = emp_json_open(writer.text, writer.length, 0, &failure);
    char copy[4096];
    if (!emp_json_next(&json) || !emp_json_copy_text(&json, json.start, copy, sizeof(copy)) ||
        strcmp(copy, text) != 0) {
        abort();
    }
    emp_free(writer.text);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    emp_json_failure_t failure = {0};
    emp_json_t json = emp_json_open((const char *)data, size, 0, &failure);
    size_t items = 0;
    while (emp_json_next(&json) && json.kind != EMP_JSON_END) {
        char text[4096];
        const bool is_text = json.kind == EMP_JSON_KEY || json.kind == EMP_JSON_STRING;
        if (is_text && emp_json_copy_text(&json, json.start, text, sizeof(text))) {
            check_string(text);
        }
        items++;
        if (items > size) {
            abort();
        }
    }
    return 0;
}
