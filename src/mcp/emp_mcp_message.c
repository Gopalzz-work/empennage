#include "message_private.h"

#include <string.h>

enum { KEY_SIZE = 64 };

bool emp_mcp_is_object(const char *text, size_t length)
{
    emp_json_failure_t failure = {.result = EMP_OK};
    emp_json_t json = emp_json_open(text, length, 0, &failure);
    return emp_json_next(&json) && json.kind == EMP_JSON_OBJECT && emp_json_finish(&json) && emp_json_next(&json) &&
           json.kind == EMP_JSON_END;
}

bool emp_mcp_next_member(emp_json_t *json, char *key, size_t size)
{
    if (!emp_json_next(json) || json->kind != EMP_JSON_KEY) {
        return false;
    }
    if (!emp_json_copy_text(json, json->start, key, size)) {
        key[0] = '\0';
    }
    return emp_json_next(json);
}

bool emp_mcp_find_item(const char *text, size_t length, const char *key, emp_mcp_item_t *item)
{
    emp_json_failure_t failure = {.result = EMP_OK};
    emp_json_t json = emp_json_open(text, length, 0, &failure);
    char found[KEY_SIZE];
    if (!emp_json_next(&json)) {
        return false;
    }
    while (emp_mcp_next_member(&json, found, sizeof(found))) {
        const size_t start = json.start;
        const emp_json_kind_t kind = json.kind;
        if (!emp_json_finish(&json)) {
            return false;
        }
        if (strcmp(found, key) == 0) {
            *item = (emp_mcp_item_t){.text = text + start, .length = json.at - start, .kind = kind};
            return true;
        }
    }
    return false;
}

bool emp_mcp_find_text(const char *text, size_t length, const char *key, char *buffer, size_t size)
{
    emp_mcp_item_t item;
    buffer[0] = '\0';
    if (!emp_mcp_find_item(text, length, key, &item) || item.kind != EMP_JSON_STRING) {
        return false;
    }
    emp_json_failure_t failure = {.result = EMP_OK};
    const emp_json_t json = emp_json_open(item.text, item.length, 0, &failure);
    return emp_json_copy_text(&json, 0, buffer, size);
}
