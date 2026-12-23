/* The values of the tokens in a theme file. */

#include "theme_file_private.h"
#include "theme_private.h"

#include <empennage/style.h>

#include <stdio.h>
#include <string.h>

enum { PATH_MAX_SIZE = 64 }; /* All names of the theme are shorter. */

/* --- Objects with fixed names --- */

/* Reads the next name of an object. field receives its place in the list of names, or count at the end of the object.
 * seen has one bit for each name that the object has. */
static bool next_field(emp_theme_file_t *file, emp_json_t *json, const char *const *names, size_t count, uint32_t *seen,
                       size_t *field)
{
    *field = count;
    if (!emp_json_next(json)) {
        return false;
    }
    if (json->kind == EMP_JSON_OBJECT_END) {
        return true;
    }
    char name[EMP_THEME_FILE_NAME_MAX];
    if (emp_json_copy_text(json, json->start, name, sizeof(name))) {
        if (strcmp(name, "$ref") == 0) {
            return emp_theme_file_fail(file, json->start, "Empennage does not support $extends and $ref.");
        }
        for (size_t i = 0; i < count; i++) {
            *field = strcmp(name, names[i]) == 0 ? i : *field;
        }
    }
    if (*field == count) {
        return emp_theme_file_fail(file, json->start, "This value has no part with this name.");
    }
    if ((*seen >> *field & 1U) != 0U) {
        return emp_theme_file_fail(file, json->start, "The value has this name two times.");
    }
    *seen |= 1U << *field;
    return emp_json_next(json);
}

/* Opens the value of a token. at is the position for the error if the token has a different type. */
static bool open_token(emp_theme_file_t *file, size_t node, size_t at, emp_theme_file_type_t type, emp_json_t *value)
{
    static const char *const messages[] = {
        [EMP_THEME_FILE_COLOR] = "The $type of this value must be \"color\".",
        [EMP_THEME_FILE_DIMENSION] = "The $type of this value must be \"dimension\".",
        [EMP_THEME_FILE_FONT] = "The $type of this value must be \"fontFamily\".",
        [EMP_THEME_FILE_SHADOW] = "The $type of this value must be \"shadow\".",
    };
    const size_t last = emp_theme_file_follow(file, node);
    if (emp_theme_file_type_of(file, last) != (uint8_t)type) {
        return emp_theme_file_fail(file, at, messages[type]);
    }
    *value = emp_json_open(file->text, file->length, file->nodes[last].value_at, &file->failure);
    return emp_json_next(value);
}

/* Opens the last item of a different value. It can be a reference to a token of this type. */
static bool open_part(emp_theme_file_t *file, emp_json_t *json, emp_theme_file_type_t type, emp_json_t *value)
{
    if (json->kind == EMP_JSON_STRING && emp_theme_file_is_reference(file, json->start)) {
        size_t node = 0;
        return emp_theme_file_find(file, json->start, &node) && open_token(file, node, json->start, type, value);
    }
    *value = emp_json_open(file->text, file->length, json->start, &file->failure);
    return emp_json_next(value) && emp_json_finish(json);
}

/* --- Colors --- */

typedef struct color_value {
    uint32_t rgb;
    double alpha;
} color_value_t;

typedef struct color_space {
    const char *name;
    emp_color_space_t space;
    double minimum[3];
    double maximum[3];
} color_space_t;

/* The format has no limit for the chroma, a and b. All colors of sRGB have less than 0.4. */
static const color_space_t color_spaces[] = {
    {"srgb", EMP_COLOR_SPACE_SRGB, {0, 0, 0}, {1, 1, 1}},
    {"srgb-linear", EMP_COLOR_SPACE_SRGB_LINEAR, {0, 0, 0}, {1, 1, 1}},
    {"hsl", EMP_COLOR_SPACE_HSL, {0, 0, 0}, {360, 100, 100}},
    {"oklab", EMP_COLOR_SPACE_OKLAB, {0, -1, -1}, {1, 1, 1}},
    {"oklch", EMP_COLOR_SPACE_OKLCH, {0, 0, 0}, {1, 1, 360}},
};

/* The components of a color. The color space can come after them in the file. */
typedef struct components {
    double values[3];
    size_t starts[3];
} components_t;

/* Returns NULL if the reader does not support the color space. */
static const color_space_t *find_color_space(const emp_json_t *json)
{
    char name[EMP_THEME_FILE_NAME_MAX];
    if (json->kind == EMP_JSON_STRING && emp_json_copy_text(json, json->start, name, sizeof(name))) {
        for (size_t i = 0; i < sizeof(color_spaces) / sizeof(color_spaces[0]); i++) {
            if (strcmp(name, color_spaces[i].name) == 0) {
                return &color_spaces[i];
            }
        }
    }
    return NULL;
}

static bool read_components(emp_theme_file_t *file, emp_json_t *json, components_t *components)
{
    if (json->kind != EMP_JSON_ARRAY) {
        return emp_theme_file_fail(file, json->start, "The components must be an array of 3 numbers.");
    }
    for (size_t i = 0; i < 3U; i++) {
        if (!emp_json_next(json)) {
            return false;
        }
        char name[sizeof("none")];
        const bool is_none = json->kind == EMP_JSON_STRING &&
                             emp_json_copy_text(json, json->start, name, sizeof(name)) && strcmp(name, "none") == 0;
        if (json->kind != EMP_JSON_NUMBER && !is_none) {
            return emp_theme_file_fail(file, json->start,
                                       "A color needs 3 components. Each one is a number or \"none\".");
        }
        components->values[i] = is_none ? 0.0 : json->number;
        components->starts[i] = json->start;
    }
    if (!emp_json_next(json)) {
        return false;
    }
    return json->kind == EMP_JSON_ARRAY_END ||
           emp_theme_file_fail(file, json->start, "A color needs 3 components, not more.");
}

static bool check_components(emp_theme_file_t *file, const color_space_t *space, const components_t *components)
{
    for (size_t i = 0; i < 3U; i++) {
        if (!(components->values[i] >= space->minimum[i] && components->values[i] <= space->maximum[i])) {
            char message[sizeof(file->failure.message)];
            (void)snprintf(message, sizeof(message), "This component of the color space %s must be from %d to %d.",
                           space->name, (int)space->minimum[i], (int)space->maximum[i]);
            return emp_theme_file_fail(file, components->starts[i], message);
        }
    }
    return true;
}

/* Reads the color whose first item json contains. */
static bool read_color(emp_theme_file_t *file, emp_json_t *json, color_value_t *color)
{
    enum { SPACE, COMPONENTS, ALPHA, HEX, FIELD_COUNT, REQUIRED = 1 << SPACE | 1 << COMPONENTS };
    static const char *const names[] = {"colorSpace", "components", "alpha", "hex"};
    const size_t start = json->start;
    const color_space_t *space = NULL;
    components_t components = {0};
    uint32_t seen = 0;
    bool is_good = json->kind == EMP_JSON_OBJECT ||
                   emp_theme_file_fail(file, start, "A color must be an object: {...}.");
    color->alpha = 1.0;
    for (size_t field = SPACE; is_good && field != FIELD_COUNT;) {
        is_good = next_field(file, json, names, FIELD_COUNT, &seen, &field);
        if (is_good && field == SPACE) {
            space = find_color_space(json);
            is_good = space != NULL ||
                      emp_theme_file_fail(file, json->start, "Empennage does not support this color space. "
                                                             "Use srgb, srgb-linear, hsl, oklab or oklch.");
        } else if (is_good && field == COMPONENTS) {
            is_good = read_components(file, json, &components);
        } else if (is_good && field == ALPHA) {
            color->alpha = json->number;
            is_good = (json->kind == EMP_JSON_NUMBER && color->alpha >= 0.0 && color->alpha <= 1.0) ||
                      emp_theme_file_fail(file, json->start, "The alpha must be a number from 0 to 1.");
        } else if (is_good && field == HEX) {
            is_good = json->kind == EMP_JSON_STRING ||
                      emp_theme_file_fail(file, json->start, "The hex value must be a text such as \"#0066cc\".");
        }
    }
    if (is_good && ((seen & REQUIRED) != REQUIRED || space == NULL)) {
        return emp_theme_file_fail(file, start, "A color needs a colorSpace and components.");
    }
    if (!is_good || !check_components(file, space, &components)) {
        return false;
    }
    color->rgb = emp_color_space_rgb(space->space, components.values);
    return true;
}

static bool set_color(emp_theme_file_t *file, emp_json_t *json, size_t offset, emp_tokens_t *tokens)
{
    color_value_t value = {0};
    if (!read_color(file, json, &value)) {
        return false;
    }
    const uint8_t opacity = (uint8_t)(value.alpha * 100.0 + 0.5);
    emp_color_t color = EMP_RGB(value.rgb);
    if (opacity == 0U) { /* An opacity of 0 is not set. */
        color = (emp_color_t)EMP_TRANSPARENT;
    } else if (opacity < 100U) {
        color.opacity = opacity;
    }
    (void)memcpy((unsigned char *)tokens + offset, &color, sizeof(color));
    return true;
}

/* --- Numbers --- */

/* Reads the length whose first item json contains. value receives logical pixels. */
static bool read_length(emp_theme_file_t *file, emp_json_t *json, double *value, size_t *number_at)
{
    enum { VALUE, UNIT, FIELD_COUNT, REQUIRED = 1 << VALUE | 1 << UNIT };
    static const char *const names[] = {"value", "unit"};
    const size_t start = json->start;
    double factor = 1.0;
    uint32_t seen = 0;
    bool is_good = json->kind == EMP_JSON_OBJECT ||
                   emp_theme_file_fail(file, start, "A dimension must be an object: {\"value\": 4, \"unit\": \"px\"}.");
    for (size_t field = VALUE; is_good && field != FIELD_COUNT;) {
        is_good = next_field(file, json, names, FIELD_COUNT, &seen, &field);
        if (is_good && field == VALUE) {
            *value = json->number;
            *number_at = json->start;
            is_good = json->kind == EMP_JSON_NUMBER ||
                      emp_theme_file_fail(file, json->start, "The value must be a number.");
        } else if (is_good && field == UNIT) {
            char unit[sizeof("rem")] = "";
            const bool is_text =
                json->kind == EMP_JSON_STRING && emp_json_copy_text(json, json->start, unit, sizeof(unit));
            const bool is_rem = is_text && strcmp(unit, "rem") == 0;
            factor = is_rem ? 16.0 : 1.0;
            is_good = is_rem || (is_text && strcmp(unit, "px") == 0) ||
                      emp_theme_file_fail(file, json->start, "The unit must be \"px\" or \"rem\".");
        }
    }
    if (is_good && seen != REQUIRED) {
        return emp_theme_file_fail(file, start, "A dimension needs a value and a unit.");
    }
    *value *= factor;
    return is_good;
}

/* Sets the number of the theme with this name, for example "radius.md". */
static bool set_number(emp_theme_file_t *file, const char *name, double value, size_t at, emp_tokens_t *tokens)
{
    emp_theme_number_t number = {0};
    if (!emp_theme_find_number(name, &number)) {
        return emp_theme_file_fail(file, at, "The theme has no number for this value."); /* set_token knows the name. */
    }
    if (!(value >= (double)number.minimum && value <= (double)number.maximum)) {
        char message[sizeof(file->failure.message)];
        (void)snprintf(message, sizeof(message), "This value must be from %d to %d pixels.", (int)number.minimum,
                       (int)number.maximum);
        return emp_theme_file_fail(file, at, message);
    }
    float result = (float)value;
    if (result == 0.0f) {
        result = EMP_ZERO; /* A value of 0 is not set. */
    }
    (void)memcpy((unsigned char *)tokens + number.offset, &result, sizeof(result));
    return true;
}

static bool set_length(emp_theme_file_t *file, emp_json_t *json, const char *name, emp_tokens_t *tokens)
{
    double value = 0.0;
    size_t at = 0;
    return read_length(file, json, &value, &at) && set_number(file, name, value, at, tokens);
}

/* --- Shadows --- */

static bool set_shadow_color(emp_theme_file_t *file, emp_json_t *json, const char *name, emp_tokens_t *tokens)
{
    const size_t start = json->start;
    emp_json_t part = {0};
    color_value_t color = {0};
    if (!open_part(file, json, EMP_THEME_FILE_COLOR, &part) || !read_color(file, &part, &color)) {
        return false;
    }
    if (color.rgb != 0U) {
        return emp_theme_file_fail(file, start, "The color of a shadow must be black. Its alpha is the opacity.");
    }
    return set_number(file, name, color.alpha * 100.0, start, tokens);
}

/* Reads the shadow whose first item json contains. path is its name in the theme, for example "shadow.md". */
static bool set_shadow(emp_theme_file_t *file, emp_json_t *json, const char *path, emp_tokens_t *tokens)
{
    enum { COLOR, INSET = 5, FIELD_COUNT, REQUIRED = (1 << INSET) - 1 };
    static const char *const names[] = {"color", "offsetX", "offsetY", "blur", "spread", "inset"};
    static const char *const suffixes[] = {".opacity", ".offset_x", ".offset_y", ".blur", ".spread", ""};
    const size_t start = json->start;
    if (json->kind != EMP_JSON_OBJECT) {
        return emp_theme_file_fail(file, start,
                                   "A shadow must be one object: {...}. LVGL draws one shadow for a widget.");
    }
    uint32_t seen = 0;
    bool is_good = true;
    for (size_t field = COLOR; is_good && field != FIELD_COUNT;) {
        is_good = next_field(file, json, names, FIELD_COUNT, &seen, &field);
        if (!is_good || field == FIELD_COUNT) {
            break;
        }
        char name[PATH_MAX_SIZE + 16];
        (void)snprintf(name, sizeof(name), "%s%s", path, suffixes[field]);
        if (field == COLOR) {
            is_good = set_shadow_color(file, json, name, tokens);
        } else if (field == INSET) {
            is_good = (json->kind == EMP_JSON_BOOL && !json->is_true) ||
                      emp_theme_file_fail(file, json->start, "Empennage has no shadow inside a widget. Use false.");
        } else {
            emp_json_t part = {0};
            is_good = open_part(file, json, EMP_THEME_FILE_DIMENSION, &part) && set_length(file, &part, name, tokens);
        }
    }
    if (is_good && (seen & REQUIRED) != REQUIRED) {
        return emp_theme_file_fail(file, start, "A shadow needs color, offsetX, offsetY, blur and spread.");
    }
    return is_good;
}

/* --- Fonts --- */

/* Reads the font family whose first item json contains. The theme uses the first name of an array. */
static bool set_font(emp_theme_file_t *file, emp_json_t *json, size_t offset, emp_tokens_t *tokens)
{
    const bool is_array = json->kind == EMP_JSON_ARRAY;
    if (is_array && !emp_json_next(json)) {
        return false;
    }
    char name[EMP_FONT_FAMILY_MAX] = "";
    if (json->kind != EMP_JSON_STRING) {
        return emp_theme_file_fail(file, json->start, "A font family must be a name or an array of names.");
    }
    if (emp_theme_file_is_reference(file, json->start)) {
        return emp_theme_file_fail(file, json->start, "Empennage does not support a reference in an array.");
    }
    if (!emp_json_copy_text(json, json->start, name, sizeof(name))) {
        return emp_json_fail(&file->failure, EMP_ERROR_LIMIT_REACHED, json->start,
                             "The name of a font family is longer than 47 bytes.");
    }
    if (name[0] == '\0') {
        return emp_theme_file_fail(file, json->start, "The name of the font family is empty.");
    }
    (void)memcpy((unsigned char *)tokens + offset, name, sizeof(name));
    while (is_array && json->kind != EMP_JSON_ARRAY_END) {
        if (!emp_json_next(json)) {
            return false;
        }
        if (json->kind != EMP_JSON_STRING && json->kind != EMP_JSON_ARRAY_END) {
            return emp_theme_file_fail(file, json->start, "A font family must be a name or an array of names.");
        }
    }
    return true;
}

/* --- Tokens of the theme --- */

/* Returns true if the token is in a group of the theme. */
static bool is_in_theme_group(const emp_theme_file_t *file, size_t node)
{
    static const char *const groups[] = {"color", "spacing", "radius", "text", "shadow", "font"};
    size_t top = node;
    for (size_t i = 0; i < EMP_JSON_DEPTH_MAX && file->nodes[top].parent != 0U; i++) {
        top = file->nodes[top].parent;
    }
    char name[EMP_THEME_FILE_NAME_MAX];
    const emp_json_t json = {.text = file->text, .length = file->length};
    if (!emp_json_copy_text(&json, file->nodes[top].name_at, name, sizeof(name))) {
        return false;
    }
    for (size_t i = 0; i < sizeof(groups) / sizeof(groups[0]); i++) {
        if (strcmp(name, groups[i]) == 0) {
            return true;
        }
    }
    return false;
}

/* Writes the path of the token, for example "text.base.size". "$root" is the value of its group, thus it is not a part
 * of the path. A path that is too long becomes empty, because the theme has no such name. */
static void write_path(const emp_theme_file_t *file, size_t node, char path[PATH_MAX_SIZE])
{
    char buffer[PATH_MAX_SIZE] = "";
    size_t start = sizeof(buffer) - 1U; /* The names come from the last one to the first one. */
    const emp_json_t json = {.text = file->text, .length = file->length};
    path[0] = '\0';
    for (size_t current = node; current != 0U; current = file->nodes[current].parent) {
        char name[EMP_THEME_FILE_NAME_MAX];
        if (!emp_json_copy_text(&json, file->nodes[current].name_at, name, sizeof(name))) {
            return;
        }
        if (current == node && strcmp(name, "$root") == 0) {
            continue;
        }
        const size_t size = strlen(name);
        const size_t dot = start < sizeof(buffer) - 1U ? 1U : 0U;
        if (size + dot > start) {
            return;
        }
        start -= dot;
        buffer[start] = dot != 0U ? '.' : buffer[start];
        start -= size;
        (void)memcpy(buffer + start, name, size);
    }
    (void)memcpy(path, buffer + start, sizeof(buffer) - start);
}

static bool set_token(emp_theme_file_t *file, size_t node, emp_tokens_t *tokens)
{
    static const struct {
        const char *name;
        size_t offset;
    } fonts[] = {
        {"font.sans", offsetof(emp_tokens_t, font.sans)},
        {"font.serif", offsetof(emp_tokens_t, font.serif)},
        {"font.mono", offsetof(emp_tokens_t, font.mono)},
    };
    char path[PATH_MAX_SIZE];
    write_path(file, node, path);
    const size_t at = file->nodes[node].value_at;
    emp_json_t value = {0};
    size_t offset = 0;
    if (emp_theme_find_color(path, &offset)) {
        return open_token(file, node, at, EMP_THEME_FILE_COLOR, &value) && set_color(file, &value, offset, tokens);
    }
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++) {
        if (strcmp(path, fonts[i].name) == 0) {
            return open_token(file, node, at, EMP_THEME_FILE_FONT, &value) &&
                   set_font(file, &value, fonts[i].offset, tokens);
        }
    }
    emp_theme_number_t number = {0};
    if (strncmp(path, "shadow.", strlen("shadow.")) != 0) {
        if (emp_theme_find_number(path, &number)) {
            return open_token(file, node, at, EMP_THEME_FILE_DIMENSION, &value) &&
                   set_length(file, &value, path, tokens);
        }
    } else {
        char name[PATH_MAX_SIZE + 16];
        (void)snprintf(name, sizeof(name), "%s.blur", path);
        if (emp_theme_find_number(name, &number)) {
            return open_token(file, node, at, EMP_THEME_FILE_SHADOW, &value) && set_shadow(file, &value, path, tokens);
        }
    }
    return emp_theme_file_fail(file, file->nodes[node].name_at,
                               "The theme has no token with this name. Put your own tokens into a different group.");
}

bool emp_theme_file_values(emp_theme_file_t *file, emp_tokens_t *tokens)
{
    bool is_good = true;
    for (size_t i = 1; i < file->count && is_good; i++) {
        if (file->nodes[i].value_at != 0U && is_in_theme_group(file, i)) {
            is_good = set_token(file, i, tokens);
        }
    }
    return is_good;
}
