#include "font_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <string.h>

static bool is_valid(const emp_font_desc_t *desc)
{
    if (desc == NULL || desc->family == NULL || desc->family[0] == '\0' ||
        memchr(desc->family, '\0', EMP_FONT_FAMILY_MAX) == NULL) {
        emp_log(EMP_LOG_ERROR, "A font needs a family name with 1 to %d bytes.", EMP_FONT_FAMILY_MAX - 1);
        return false;
    }
    if (desc->path == NULL && desc->data == NULL) {
        emp_log(EMP_LOG_ERROR, "The font %s has no path and no data.", desc->family);
        return false;
    }
    return true;
}

static emp_result_t add_file(const emp_font_desc_t *desc, const char *name)
{
    font_file_t file = {.content = {.data = desc->data, .size = desc->size}, .fallback = desc->fallback};
    (void)memcpy(file.family, desc->family, strlen(desc->family) + 1U); /* is_valid examined the length. */
    if (desc->path != NULL) {
        const emp_result_t read_result = emp_font_file_read(desc->path, &file.owned, &file.content.size);
        if (read_result != EMP_OK) {
            emp_log(EMP_LOG_ERROR, "The font file %s: %s.", name, emp_result_text(read_result));
            return read_result;
        }
        file.content.data = file.owned;
    }
    emp_result_t result = emp_font_file_check(file.content, name);
    if (result == EMP_OK) {
        result = emp_font_files_add(&file);
        if (result != EMP_OK) {
            emp_log(EMP_LOG_ERROR, "The font %s cannot be used: %s.", name, emp_result_text(result));
        }
    }
    if (result != EMP_OK) {
        emp_free(file.owned);
    }
    return result;
}

emp_result_t emp_font_add(const emp_font_desc_t *desc)
{
    emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (!is_valid(desc)) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    result = add_file(desc, desc->path != NULL ? desc->path : desc->family);
    if (result == EMP_OK) {
        emp_text_update_fonts();
    }
    return result;
}
