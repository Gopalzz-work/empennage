#include "inspector_view.h"

#include <stdio.h>
#include <string.h>

enum { LABEL_COUNT = 4, LINE_MAX = 128 };

/* The labels in the order of the panel */
typedef struct view {
    const char *texts[LABEL_COUNT]; /* the text about the widget, then the fields, the values and the sources */
    size_t count;
} view_t;

static lv_obj_tree_walk_res_t add_label(lv_obj_t *widget, void *user_data)
{
    view_t *view = user_data;
    if (lv_obj_check_type(widget, &lv_label_class) && view->count < LABEL_COUNT) {
        view->texts[view->count] = lv_label_get_text(widget);
        view->count++;
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

static bool read_view(const lv_obj_t *screen, view_t *view)
{
    *view = (view_t){0};
    lv_obj_tree_walk(lv_display_get_layer_sys(lv_obj_get_display(screen)), add_label, view);
    return view->count == LABEL_COUNT;
}

bool view_is_open(const lv_obj_t *screen)
{
    return lv_obj_get_child_count(lv_display_get_layer_sys(lv_obj_get_display(screen))) > 0U;
}

bool view_has(const lv_obj_t *screen, const char *text)
{
    view_t view;
    return read_view(screen, &view) && strstr(view.texts[0], text) != NULL;
}

/* Copies one line. Returns false after the last line. */
static bool copy_line(const char *text, size_t number, char line[LINE_MAX])
{
    for (size_t i = 0; i < number; i++) {
        text = strchr(text, '\n');
        if (text == NULL) {
            return false;
        }
        text++;
    }
    (void)snprintf(line, LINE_MAX, "%.*s", (int)strcspn(text, "\n"), text);
    return true;
}

/* Finds a field after the title of the part. An empty line ends the main part. */
static bool find_line(const view_t *view, const char *part, const char *field, size_t *number)
{
    bool is_in_part = part == NULL;
    char name[LINE_MAX];
    for (size_t i = 0; copy_line(view->texts[1], i, name); i++) {
        if (is_in_part && strcmp(name, field) == 0) {
            *number = i;
            return true;
        }
        if (name[0] == '\0') {
            is_in_part = false;
        } else if (part != NULL && strcmp(name, part) == 0) {
            is_in_part = true;
        }
    }
    return false;
}

bool view_has_line(const lv_obj_t *screen, const char *part, const char *field, const char *value, const char *source)
{
    view_t view;
    size_t number = 0;
    char found_value[LINE_MAX];
    char found_source[LINE_MAX];
    if (!read_view(screen, &view) || !find_line(&view, part, field, &number) ||
        !copy_line(view.texts[2], number, found_value) || !copy_line(view.texts[3], number, found_source)) {
        (void)printf("The panel has no line for %s.\n", field);
        return false;
    }
    if (strcmp(found_value, value) != 0 || strcmp(found_source, source) != 0) {
        (void)printf("%s is \"%s\" from \"%s\".\n", field, found_value, found_source);
        return false;
    }
    return true;
}

bool view_has_field(const lv_obj_t *screen, const char *field)
{
    view_t view;
    size_t number = 0;
    return read_view(screen, &view) && find_line(&view, NULL, field, &number);
}
