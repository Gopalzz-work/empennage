/* Equal styles share one copy. */

#include "style_private.h"

#include <emp_internal/memory.h>

#include <string.h>

static emp_shared_style_t *first_style;

/* The name is after the values, and it is not a part of them. */
enum { VALUES_SIZE = offsetof(emp_style_t, name) };

/* The FNV-1a hash. It makes the search fast. memcmp decides. */
static uint32_t hash_values(const emp_style_t *copy)
{
    const unsigned char *bytes = (const unsigned char *)copy;
    uint32_t hash = 2166136261U;
    for (size_t i = 0; i < VALUES_SIZE; i++) {
        hash = (hash ^ bytes[i]) * 16777619U;
    }
    return hash;
}

bool emp_shared_style_has_name(const emp_shared_style_t *shared, const char *name)
{
    if (shared->style.name == NULL || name == NULL) {
        return shared->style.name == name;
    }
    return strcmp(shared->style.name, name) == 0;
}

bool emp_shared_style_has_values(const emp_shared_style_t *shared, const emp_style_t *copy)
{
    return memcmp(&shared->style, copy, VALUES_SIZE) == 0;
}

emp_shared_style_t *emp_shared_style_get(const emp_style_t *style)
{
    emp_style_t copy;
    emp_style_copy(&copy, style);
    const uint32_t hash = hash_values(&copy);
    for (emp_shared_style_t *shared = first_style; shared != NULL; shared = shared->next) {
        if (shared->hash == hash && emp_shared_style_has_values(shared, &copy) &&
            emp_shared_style_has_name(shared, style->name)) {
            shared->user_count++;
            return shared;
        }
    }
    emp_shared_style_t *shared = emp_alloc(sizeof(*shared));
    if (shared == NULL) {
        return NULL;
    }
    shared->next = first_style;
    shared->user_count = 1;
    shared->hash = hash;
    (void)memcpy(&shared->style, &copy, sizeof(copy)); /* also the bytes between the members */
    first_style = shared;
    return shared;
}

void emp_shared_style_release(emp_shared_style_t *shared)
{
    shared->user_count--;
    if (shared->user_count > 0U) {
        return;
    }
    emp_shared_style_t **place = &first_style;
    while (*place != NULL && *place != shared) {
        place = &(*place)->next;
    }
    if (*place != NULL) {
        *place = shared->next;
    }
    emp_free(shared);
}
