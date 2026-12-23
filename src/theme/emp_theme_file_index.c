/* The list of the groups and tokens of a theme file, and the references between the tokens. */

#include "theme_file_private.h"

#include <string.h>

/* In the order of emp_theme_file_type_t. The first type has the number 1. */
static const char *const type_names[] = {
    "color", "dimension", "fontFamily", "shadow", "fontWeight", "duration", "cubicBezier",
    "number", "strokeStyle", "border", "transition", "gradient", "typography",
};

enum { TYPE_COUNT = sizeof(type_names) / sizeof(type_names[0]) };

bool emp_theme_file_fail(emp_theme_file_t *file, size_t at, const char *message)
{
    return emp_json_fail(&file->failure, EMP_ERROR_BAD_FORMAT, at, message);
}

static bool fail_limit(emp_theme_file_t *file, size_t at, const char *message)
{
    return emp_json_fail(&file->failure, EMP_ERROR_LIMIT_REACHED, at, message);
}

/* --- Names --- */

/* The FNV-1a hash */
static uint32_t hash_of(const char *name)
{
    uint32_t hash = 2166136261U;
    for (const char *byte = name; *byte != '\0'; byte++) {
        hash = (hash ^ (unsigned char)*byte) * 16777619U;
    }
    return hash;
}

static bool has_name(const emp_theme_file_t *file, const emp_theme_file_node_t *node, const char *name)
{
    char buffer[EMP_THEME_FILE_NAME_MAX];
    const emp_json_t json = {.text = file->text, .length = file->length};
    return emp_json_copy_text(&json, node->name_at, buffer, sizeof(buffer)) && strcmp(buffer, name) == 0;
}

/* Returns 0 if the group has no such group or token. */
static size_t find_child(const emp_theme_file_t *file, size_t parent, const char *name)
{
    const uint32_t hash = hash_of(name);
    for (size_t i = 1; i < file->count; i++) {
        const emp_theme_file_node_t *node = &file->nodes[i];
        if (node->parent == parent && node->name_hash == hash && has_name(file, node, name)) {
            return i;
        }
    }
    return 0;
}

/* --- Groups and tokens --- */

static bool add_child(emp_theme_file_t *file, emp_json_t *json, const char *name, size_t *current)
{
    const size_t name_at = json->start;
    if (strpbrk(name, "{}.") != NULL) {
        return emp_theme_file_fail(file, name_at, "A name cannot contain \"{\", \"}\" or \".\".");
    }
    if (file->nodes[*current].value_at != 0U) {
        return emp_theme_file_fail(file, name_at, "A token cannot contain a different token or a group.");
    }
    if (find_child(file, *current, name) != 0U) {
        return emp_theme_file_fail(file, name_at, "The group has this name two times.");
    }
    if (!emp_json_next(json)) {
        return false;
    }
    if (json->kind != EMP_JSON_OBJECT) {
        return emp_theme_file_fail(file, json->start, "A group or a token must be an object: {...}.");
    }
    if (file->count > EMP_THEME_FILE_NODES_MAX) {
        return fail_limit(file, name_at, "The file has more than 1024 groups and tokens.");
    }
    file->nodes[*current].has_children = true;
    file->nodes[file->count] = (emp_theme_file_node_t){
        .name_at = (uint32_t)name_at, .name_hash = hash_of(name), .parent = (uint16_t)*current};
    *current = file->count;
    file->count++;
    return true;
}

static bool read_type(emp_theme_file_t *file, const emp_json_t *json, emp_theme_file_node_t *node)
{
    if (node->type != EMP_THEME_FILE_NO_TYPE) {
        return emp_theme_file_fail(file, json->start, "A group or a token can have only one $type.");
    }
    char name[EMP_THEME_FILE_NAME_MAX];
    if (json->kind == EMP_JSON_STRING && emp_json_copy_text(json, json->start, name, sizeof(name))) {
        for (size_t i = 0; i < TYPE_COUNT; i++) {
            if (strcmp(name, type_names[i]) == 0) {
                node->type = (uint8_t)(i + 1U);
                return true;
            }
        }
    }
    return emp_theme_file_fail(file, json->start, "The format has no $type with this name.");
}

static bool read_token_value(emp_theme_file_t *file, emp_json_t *json, size_t index)
{
    emp_theme_file_node_t *node = &file->nodes[index];
    if (index == 0U || node->has_children) {
        return emp_theme_file_fail(file, json->start, "This is a group with other tokens. It cannot have a $value.");
    }
    if (node->value_at != 0U) {
        return emp_theme_file_fail(file, json->start, "A token can have only one $value.");
    }
    node->value_at = (uint32_t)json->start;
    return emp_json_finish(json);
}

/* Reads a property whose name starts with "$". */
static bool read_property(emp_theme_file_t *file, emp_json_t *json, const char *name, size_t index)
{
    const size_t name_at = json->start;
    if (strcmp(name, "$extends") == 0 || strcmp(name, "$ref") == 0) {
        return emp_theme_file_fail(file, name_at, "Empennage does not support $extends and $ref.");
    }
    if (!emp_json_next(json)) {
        return false;
    }
    if (strcmp(name, "$type") == 0) {
        return read_type(file, json, &file->nodes[index]);
    }
    if (strcmp(name, "$value") == 0) {
        return read_token_value(file, json, index);
    }
    bool is_correct = false;
    if (strcmp(name, "$description") == 0) {
        is_correct = json->kind == EMP_JSON_STRING;
    } else if (strcmp(name, "$deprecated") == 0) {
        is_correct = json->kind == EMP_JSON_STRING || json->kind == EMP_JSON_BOOL;
    } else if (strcmp(name, "$extensions") == 0) {
        is_correct = json->kind == EMP_JSON_OBJECT;
    } else {
        return emp_theme_file_fail(file, name_at, "The format has no property with this name.");
    }
    return is_correct ? emp_json_finish(json)
                      : emp_theme_file_fail(file, json->start, "This property has a value of the wrong kind.");
}

static bool read_member(emp_theme_file_t *file, emp_json_t *json, size_t *current)
{
    char name[EMP_THEME_FILE_NAME_MAX];
    if (!emp_json_copy_text(json, json->start, name, sizeof(name))) {
        return fail_limit(file, json->start, "This name is longer than 63 bytes.");
    }
    if (name[0] == '$' && strcmp(name, "$root") != 0) {
        return read_property(file, json, name, *current);
    }
    return add_child(file, json, name, current);
}

static bool read_nodes(emp_theme_file_t *file)
{
    emp_json_t json = emp_json_open(file->text, file->length, 0, &file->failure);
    if (!emp_json_next(&json)) {
        return false;
    }
    if (json.kind != EMP_JSON_OBJECT) {
        return emp_theme_file_fail(file, json.start, "A theme file must be one object: {...}.");
    }
    size_t current = 0;
    while (json.depth > 0U) {
        if (!emp_json_next(&json)) {
            return false;
        }
        if (json.kind == EMP_JSON_KEY) {
            if (!read_member(file, &json, &current)) {
                return false;
            }
            continue;
        }
        const emp_theme_file_node_t *node = &file->nodes[current];
        if (node->value_at == 0U && current != 0U && has_name(file, node, "$root")) {
            return emp_theme_file_fail(file, node->name_at, "$root must be a token with a $value.");
        }
        current = node->parent;
    }
    return emp_json_next(&json); /* The file must end here. */
}

/* --- References --- */

bool emp_theme_file_is_reference(const emp_theme_file_t *file, size_t at)
{
    return file->length - at > 1U && file->text[at] == '"' && file->text[at + 1U] == '{';
}

bool emp_theme_file_find(emp_theme_file_t *file, size_t at, size_t *node)
{
    char path[EMP_THEME_FILE_REFERENCE_MAX];
    const emp_json_t json = {.text = file->text, .length = file->length};
    if (!emp_json_copy_text(&json, at, path, sizeof(path))) {
        return fail_limit(file, at, "This reference is longer than 255 bytes.");
    }
    char *name = path + 1;
    const size_t size = strcspn(name, "{}");
    if (strcmp(name + size, "}") != 0) {
        return emp_theme_file_fail(file, at, "A reference must have the form \"{group.token}\".");
    }
    name[size] = '\0';
    size_t current = 0;
    for (bool has_more = true; has_more;) {
        const size_t name_size = strcspn(name, ".");
        has_more = name[name_size] == '.';
        name[name_size] = '\0';
        current = find_child(file, current, name);
        if (current == 0U) {
            return emp_theme_file_fail(file, at, "The file has no token with the name in this reference.");
        }
        name += has_more ? name_size + 1U : 0U;
    }
    if (file->nodes[current].value_at == 0U) {
        return emp_theme_file_fail(file, at, "This reference names a group. It must name a token.");
    }
    *node = current;
    return true;
}

size_t emp_theme_file_follow(const emp_theme_file_t *file, size_t node)
{
    size_t current = node;
    for (size_t i = 0; i < EMP_THEME_FILE_CHAIN_MAX && file->nodes[current].target != 0U; i++) {
        current = file->nodes[current].target;
    }
    return current;
}

uint8_t emp_theme_file_type_of(const emp_theme_file_t *file, size_t node)
{
    size_t current = node;
    for (size_t i = 0; i < EMP_JSON_DEPTH_MAX && file->nodes[current].type == EMP_THEME_FILE_NO_TYPE; i++) {
        current = file->nodes[current].parent; /* The parent of the file is the file. */
    }
    return file->nodes[current].type;
}

/* Checks the references that start at this token. All targets are known. */
static bool check_chain(emp_theme_file_t *file, size_t first)
{
    size_t current = first;
    size_t steps = 0;
    while (file->nodes[current].target != 0U && steps <= file->count) {
        current = file->nodes[current].target;
        steps++;
        if (current == first) {
            break;
        }
    }
    const emp_theme_file_node_t *node = &file->nodes[current];
    if (node->target != 0U) { /* After more steps than tokens, the current token is a part of a circle. */
        return emp_theme_file_fail(file, node->value_at, "This reference is a part of a circle of references.");
    }
    if (steps > EMP_THEME_FILE_CHAIN_MAX) {
        return fail_limit(file, file->nodes[first].value_at, "More than 32 references follow each other.");
    }
    const uint8_t type = emp_theme_file_type_of(file, current);
    if (type == EMP_THEME_FILE_NO_TYPE) {
        return emp_theme_file_fail(file, node->name_at, "This token has no $type, and its groups have none.");
    }
    if (file->nodes[first].type != EMP_THEME_FILE_NO_TYPE && file->nodes[first].type != type) {
        return emp_theme_file_fail(file, file->nodes[first].value_at,
                                   "This reference names a token with a different $type.");
    }
    return true;
}

bool emp_theme_file_index(emp_theme_file_t *file)
{
    file->count = 1;
    file->nodes[0] = (emp_theme_file_node_t){0};
    bool is_good = read_nodes(file);
    for (size_t i = 1; i < file->count && is_good; i++) {
        const size_t value_at = file->nodes[i].value_at;
        size_t target = 0;
        if (value_at != 0U && emp_theme_file_is_reference(file, value_at)) {
            is_good = emp_theme_file_find(file, value_at, &target);
            file->nodes[i].target = (uint16_t)target;
        }
    }
    for (size_t i = 1; i < file->count && is_good; i++) {
        is_good = file->nodes[i].value_at == 0U || check_chain(file, i);
    }
    return is_good;
}
