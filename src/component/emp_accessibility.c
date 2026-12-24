/* The role and the name of a widget, for a screen reader. */

#include "component_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>

typedef struct accessibility {
    emp_role_t role;
    char *name;        /* never NULL */
    bool follows_text; /* The name is the visible text of a component. */
} accessibility_t;

static void delete_accessibility(lv_event_t *event)
{
    accessibility_t *facts = lv_event_get_user_data(event);
    emp_free(facts->name);
    emp_free(facts);
}

static accessibility_t *find_facts(const lv_obj_t *widget)
{
    return emp_component_event_data(widget, delete_accessibility);
}

/* Returns the facts of the widget and makes them if they do not exist. Returns NULL if there is no memory. */
static accessibility_t *get_facts(lv_obj_t *widget)
{
    accessibility_t *facts = find_facts(widget);
    if (facts != NULL) {
        return facts;
    }
    facts = emp_alloc_zeroed(1, sizeof(*facts));
    if (facts != NULL && lv_obj_add_event_cb(widget, delete_accessibility, LV_EVENT_DELETE, facts) == NULL) {
        emp_free(facts);
        return NULL;
    }
    return facts;
}

/* After an error, the widget keeps its old role and name. */
static emp_result_t set_facts(lv_obj_t *widget, emp_role_t role, const char *name, bool follows_text)
{
    char *copy = emp_component_copy_text(name);
    accessibility_t *facts = copy != NULL ? get_facts(widget) : NULL;
    if (facts == NULL) {
        emp_free(copy);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_free(facts->name); /* The new name can be a part of the old one, thus the copy comes first. */
    *facts = (accessibility_t){.role = role, .name = copy, .follows_text = follows_text};
    return EMP_OK;
}

emp_result_t emp_accessibility_set(lv_obj_t *widget, emp_role_t role, const char *name)
{
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (widget == NULL || (uint32_t)role > (uint32_t)EMP_ROLE_TABLE) {
        emp_log(EMP_LOG_ERROR, "emp_accessibility_set needs a widget and a value of emp_role_t.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return set_facts(widget, role, name, false);
}

emp_result_t emp_accessibility_start(lv_obj_t *widget, emp_role_t role, const char *name, const char *text)
{
    return set_facts(widget, role, name != NULL ? name : text, name == NULL);
}

emp_result_t emp_accessibility_follow_text(lv_obj_t *widget, const char *text)
{
    const accessibility_t *facts = find_facts(widget);
    return facts != NULL && facts->follows_text ? set_facts(widget, facts->role, text, true) : EMP_OK;
}

emp_role_t emp_accessibility_role(const lv_obj_t *widget)
{
    const bool is_valid = emp_check_ui_call() == EMP_OK && widget != NULL;
    const accessibility_t *facts = is_valid ? find_facts(widget) : NULL;
    return facts != NULL ? facts->role : EMP_ROLE_NONE;
}

const char *emp_accessibility_name(const lv_obj_t *widget)
{
    const bool is_valid = emp_check_ui_call() == EMP_OK && widget != NULL;
    const accessibility_t *facts = is_valid ? find_facts(widget) : NULL;
    return facts != NULL ? facts->name : "";
}
