/* The changes of the agent. Each widget has one entry or none: the agent made the widget, or it has a preview style, or
 * both. The app does not know the entries. If it deletes a widget, the entry goes away. */

#include "mcp_private.h"

#include <emp_internal/memory.h>
#include <emp_internal/style.h>

#include <string.h>

enum { FIELD_NAME_SIZE = 64, VALUE_SIZE = 128, ENTRIES_MAX = 256 };

typedef struct entry {
    uint32_t number;
    bool is_created;
    bool has_style;
    emp_style_t style;
} entry_t;

static entry_t *entries;
static size_t entry_count;

static entry_t *find_entry(uint32_t number)
{
    for (size_t i = 0; i < entry_count; i++) {
        if (entries[i].number == number) {
            return &entries[i];
        }
    }
    return NULL;
}

bool emp_mcp_has_preview(uint32_t number)
{
    return find_entry(number) != NULL;
}

void emp_mcp_preview_forget(uint32_t number)
{
    entry_t *entry = find_entry(number);
    if (entry == NULL) {
        return;
    }
    const size_t index = (size_t)(entry - entries);
    entry_count--;
    (void)memmove(entry, entry + 1, (entry_count - index) * sizeof(*entry)); /* The order stays the same. */
    if (entry_count == 0U) {
        emp_free(entries);
        entries = NULL;
    }
}

/* Returns the entry of the widget, or a new one. Returns NULL after an error. */
static entry_t *get_entry(emp_mcp_call_t *call, lv_obj_t *widget)
{
    const uint32_t number = emp_mcp_number_of(widget);
    entry_t *entry = find_entry(number);
    if (entry != NULL) {
        return entry;
    }
    if (entry_count == ENTRIES_MAX) {
        (void)emp_mcp_fail(call, "The preview has changes on %d widgets. Remove some of them.", (int)ENTRIES_MAX);
        return NULL;
    }
    entry_t *larger = number != 0U ? emp_realloc(entries, (entry_count + 1U) * sizeof(*larger)) : NULL;
    if (larger == NULL) {
        (void)emp_mcp_fail(call, "There is no memory for the preview.");
        return NULL;
    }
    entries = larger;
    entries[entry_count] = (entry_t){.number = number};
    entry_count++;
    return &entries[entry_count - 1U];
}

bool emp_mcp_preview_add_widget(emp_mcp_call_t *call, lv_obj_t *widget)
{
    entry_t *entry = get_entry(call, widget);
    if (entry != NULL) {
        entry->is_created = true;
    }
    return entry != NULL;
}

/* --- Read a style --- */

/* Sets one value of the style. json is at the value. */
static bool read_value(emp_mcp_call_t *call, const emp_json_t *json, const char *block, const char *field, size_t index,
                       emp_style_t *style)
{
    char text[VALUE_SIZE];
    emp_style_input_t input = {.number = json->number};
    if (json->kind == EMP_JSON_STRING) {
        input.text = text;
        if (!emp_json_copy_text(json, json->start, text, sizeof(text))) {
            return emp_mcp_fail(call, "The value of \"%s\" is too long.", field);
        }
    } else if (json->kind != EMP_JSON_NUMBER) {
        return emp_mcp_fail(call, "The value of \"%s\" must be a number or a text.", field);
    }
    char error[EMP_MCP_ERROR_MAX];
    return emp_style_read_field(style, block, field, index, input, error, sizeof(error)) == EMP_OK ||
           emp_mcp_fail(call, "%s", error);
}

/* Reads the value of a field. An array is a list of tracks. */
static bool read_field(emp_mcp_call_t *call, emp_json_t *json, const char *block, const char *field, emp_style_t *style)
{
    if (json->kind != EMP_JSON_ARRAY) {
        return read_value(call, json, block, field, 0, style);
    }
    bool is_correct = emp_json_next(json);
    if (is_correct && json->kind == EMP_JSON_ARRAY_END) {
        return emp_mcp_fail(call, "The list of \"%s\" is empty.", field);
    }
    for (size_t i = 0; is_correct && json->kind != EMP_JSON_ARRAY_END; i++) {
        is_correct = read_value(call, json, block, field, i, style) && emp_json_next(json);
    }
    return is_correct;
}

/* Reads the fields of one block. json is behind "{". block is NULL for the base block. */
static bool read_block(emp_mcp_call_t *call, emp_json_t *json, const char *block, emp_style_t *style)
{
    size_t count = 0;
    while (emp_json_next(json) && json->kind == EMP_JSON_KEY) {
        char name[FIELD_NAME_SIZE];
        if (!emp_json_copy_text(json, json->start, name, sizeof(name))) {
            return emp_mcp_fail(call, "A name in the style is too long.");
        }
        if (!emp_json_next(json)) {
            return false;
        }
        const bool is_block = json->kind == EMP_JSON_OBJECT;
        if (is_block && block != NULL) {
            return emp_mcp_fail(call, "The block \"%s\" cannot contain the block \"%s\".", block, name);
        }
        if (is_block ? !emp_json_finish(json) : !read_field(call, json, block, name, style)) {
            return false;
        }
        count++;
    }
    return count > 0U || emp_mcp_fail(call, "The %s \"%s\" has no field.", block != NULL ? "block" : "argument",
                                      block != NULL ? block : "style");
}

/* Reads the argument "style". First come the base fields, then the blocks. */
static bool read_style(emp_mcp_call_t *call, const emp_json_t *value, emp_style_t *style)
{
    emp_json_t json = *value;
    if (!read_block(call, &json, NULL, style)) {
        return false;
    }
    json = *value;
    while (emp_json_next(&json) && json.kind == EMP_JSON_KEY) {
        const size_t name_at = json.start;
        if (!emp_json_next(&json)) {
            return false;
        }
        if (json.kind == EMP_JSON_OBJECT) {
            char name[FIELD_NAME_SIZE];
            (void)emp_json_copy_text(&json, name_at, name, sizeof(name)); /* read_block accepted it. */
            if (!read_block(call, &json, name, style)) {
                return false;
            }
        } else if (!emp_json_finish(&json)) {
            return false;
        }
    }
    char error[EMP_MCP_ERROR_MAX];
    return !emp_style_has_error(style, error, sizeof(error)) || emp_mcp_fail(call, "%s", error);
}

/* --- Apply and remove --- */

/* A callback of the app can delete the widget when its style changes. The entry then goes away, thus the functions below find
 * it again after each change. */

/* Returns false if there is no memory for the change. The widget then keeps the style. */
static bool remove_style(emp_mcp_call_t *call, uint32_t number)
{
    entry_t *entry = find_entry(number);
    lv_obj_t *widget = emp_mcp_widget_of(number);
    if (entry == NULL || widget == NULL || !entry->has_style) {
        return true;
    }
    const emp_style_t style = entry->style;
    /* The app can have a style with the same values, thus the name is important. */
    const emp_result_t result = emp_style_remove_named(widget, &style);
    if (result != EMP_OK && result != EMP_ERROR_INVALID_ARGUMENT) { /* The app can remove the style itself. */
        return emp_mcp_fail(call, "The preview style stays: %s", emp_result_text(result));
    }
    entry = find_entry(number);
    if (entry != NULL) {
        entry->has_style = false;
    }
    return true;
}

/* Applies the style and stores it. The widget has no preview style now. */
static emp_result_t apply_style(uint32_t number, const emp_style_t *style)
{
    const emp_result_t result = emp_style_apply(emp_mcp_widget_of(number), style);
    entry_t *entry = find_entry(number);
    if (result == EMP_OK && entry != NULL) {
        entry->style = *style;
        entry->has_style = true;
    }
    return result;
}

/* Replaces the preview style of a widget. old is its entry. After an error, the widget has the old style. */
static bool replace_style(emp_mcp_call_t *call, entry_t old, const emp_style_t *style)
{
    if (!remove_style(call, old.number)) {
        return false;
    }
    emp_result_t result = EMP_OK;
    if (emp_mcp_widget_of(old.number) != NULL) {
        result = apply_style(old.number, style);
    }
    if (emp_mcp_widget_of(old.number) == NULL) {
        return emp_mcp_fail(call, "The app deleted the widget when its style changed.");
    }
    if (result != EMP_OK && old.has_style) {
        (void)apply_style(old.number, &old.style);
    }
    return result == EMP_OK || emp_mcp_fail(call, "The widget does not accept the style: %s", emp_result_text(result));
}

bool emp_mcp_preview_apply(emp_mcp_call_t *call, lv_obj_t *widget)
{
    emp_json_t json;
    if (!emp_mcp_find(call, "style", &json)) {
        return true;
    }
    emp_style_t style = {.name = "MCP preview"}; /* No style of an app has this name. */
    if (!read_style(call, &json, &style)) {
        return emp_mcp_fail(call, "The style is not correct.");
    }
    const entry_t *entry = get_entry(call, widget);
    if (entry == NULL) {
        return false;
    }
    const uint32_t number = entry->number;
    const bool is_applied = replace_style(call, *entry, &style);
    entry = find_entry(number);
    if (entry != NULL && !entry->has_style && !entry->is_created) {
        emp_mcp_preview_forget(number);
    }
    return is_applied;
}

void emp_mcp_set_style(emp_mcp_call_t *call)
{
    lv_obj_t *widget = emp_mcp_read_widget(call, "widget");
    const uint32_t number = widget != NULL ? emp_mcp_number_of(widget) : 0U;
    if (widget != NULL && emp_mcp_preview_apply(call, widget)) {
        emp_mcp_write_description(call, number);
    }
}

/* Removes the changes of one entry. The entry goes away, and with a widget also the entries of the widgets in it. Returns
 * false after an error. The entry then stays. */
static bool remove_entry(emp_mcp_call_t *call, const entry_t *entry)
{
    const uint32_t number = entry->number;
    lv_obj_t *widget = emp_mcp_widget_of(number);
    if (widget != NULL && entry->is_created) {
        lv_obj_delete(widget);
    } else if (!remove_style(call, number)) {
        return false;
    }
    emp_mcp_preview_forget(number);
    return true;
}

void emp_mcp_remove_preview(emp_mcp_call_t *call)
{
    lv_obj_t *widget = emp_mcp_read_widget(call, "widget");
    if (call->answer->error[0] != '\0') {
        return;
    }
    const size_t old_count = entry_count;
    if (widget != NULL) {
        const entry_t *entry = find_entry(emp_mcp_number_of(widget));
        if (entry == NULL) {
            (void)emp_mcp_fail(call, "The widget has no preview.");
            return;
        }
        (void)remove_entry(call, entry);
    } else {
        /* The newest change goes first, thus each older one finds the state that it made. */
        bool is_removed = true;
        while (is_removed && entries != NULL && entry_count > 0U) {
            is_removed = remove_entry(call, &entries[entry_count - 1U]);
        }
    }
    emp_json_write_object(&call->answer->json);
    emp_json_write_key(&call->answer->json, "removed");
    emp_json_write_number(&call->answer->json, (double)(old_count - entry_count));
    emp_json_write_object_end(&call->answer->json);
}
