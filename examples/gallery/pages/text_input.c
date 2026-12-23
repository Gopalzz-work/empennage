#include "gallery.h"
#include "gallery_tools.h"

typedef enum variant {
    WITH_TEXT,
    PLACEHOLDER,
    READ_ONLY,
    WITH_ERROR,
    VARIANT_COUNT
} variant_t;

static const char *const names[VARIANT_COUNT] = {
    [WITH_TEXT] = "With a text", [PLACEHOLDER] = "Placeholder", [READ_ONLY] = "Read-only", [WITH_ERROR] = "Error"};

static lv_obj_t *create(lv_obj_t *parent, size_t variant, emp_size_t size)
{
    static const emp_style_t style = {.w = 36};
    return emp_text_input_create(parent, &(emp_text_input_desc_t){
                                             .text = variant == PLACEHOLDER ? NULL : "Hamburg",
                                             .placeholder = "City",
                                             .size = size,
                                             .read_only = variant == READ_ONLY,
                                             .error = variant == WITH_ERROR,
                                             .style = &style,
                                         });
}

static bool build(lv_obj_t *page)
{
    bool added = true;
    for (size_t i = 0; i < VARIANT_COUNT && added; i++) {
        added = gallery_add_states(page, names[i], create, i);
    }
    return added;
}

const gallery_page_t gallery_page_text_input = {
    .name = "text_input",
    .title = "Text input",
    .text = "One line of text. Shift with the arrow keys selects, and Ctrl+C, Ctrl+X and Ctrl+V use the clipboard.",
    .build = build,
};
