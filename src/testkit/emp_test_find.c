/* Finds a widget by its role and its name. */

#include <emp_internal/log.h>
#include <empennage/component.h>
#include <empennage/display.h>
#include <empennage/testkit.h>

#include <stdint.h>
#include <string.h>

enum { CANDIDATES_MAX = 20 }; /* in the log */

static const char *const role_names[] = {
    [EMP_ROLE_NONE] = "EMP_ROLE_NONE",
    [EMP_ROLE_TEXT] = "EMP_ROLE_TEXT",
    [EMP_ROLE_BUTTON] = "EMP_ROLE_BUTTON",
    [EMP_ROLE_TEXT_INPUT] = "EMP_ROLE_TEXT_INPUT",
    [EMP_ROLE_CHECKBOX] = "EMP_ROLE_CHECKBOX",
    [EMP_ROLE_SWITCH] = "EMP_ROLE_SWITCH",
    [EMP_ROLE_SLIDER] = "EMP_ROLE_SLIDER",
    [EMP_ROLE_SELECT] = "EMP_ROLE_SELECT",
    [EMP_ROLE_TABS] = "EMP_ROLE_TABS",
    [EMP_ROLE_DIALOG] = "EMP_ROLE_DIALOG",
    [EMP_ROLE_TABLE] = "EMP_ROLE_TABLE",
};
enum { ROLE_COUNT = sizeof(role_names) / sizeof(role_names[0]) };

typedef struct search {
    emp_role_t role;
    const char *name;
    lv_obj_t *match; /* the first one */
    uint32_t match_count;
    uint32_t candidate_count;
} search_t;

static bool has_name(const search_t *search, const lv_obj_t *widget)
{
    return strcmp(emp_accessibility_name(widget), search->name) == 0;
}

static bool is_match(const search_t *search, const lv_obj_t *widget)
{
    return emp_accessibility_role(widget) == search->role && has_name(search, widget);
}

static lv_obj_tree_walk_res_t count_match(lv_obj_t *widget, void *user_data)
{
    search_t *search = user_data;
    if (is_match(search, widget)) {
        search->match = search->match_count == 0U ? widget : search->match;
        search->match_count++;
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

/* --- The log of a search without a result --- */

/* If several widgets match, only they are candidates. */
static bool is_candidate(const search_t *search, const lv_obj_t *widget)
{
    if (search->match_count > 0U) {
        return is_match(search, widget);
    }
    return emp_accessibility_role(widget) == search->role || (search->name[0] != '\0' && has_name(search, widget));
}

static lv_obj_tree_walk_res_t log_candidate(lv_obj_t *widget, void *user_data)
{
    search_t *search = user_data;
    if (!is_candidate(search, widget)) {
        return LV_OBJ_TREE_WALK_NEXT;
    }
    search->candidate_count++;
    if (search->candidate_count <= CANDIDATES_MAX) {
        const float scale = emp_display_scale(lv_obj_get_display(widget));
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        emp_log(EMP_LOG_ERROR, "  %s \"%s\" at (%.0f, %.0f)%s", role_names[emp_accessibility_role(widget)],
                emp_accessibility_name(widget), (double)((float)area.x1 / scale), (double)((float)area.y1 / scale),
                lv_obj_is_visible(widget) ? "" : ", not visible");
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

static void log_candidates(lv_obj_t *root, search_t *search)
{
    if (search->match_count == 0U) {
        emp_log(EMP_LOG_ERROR, "emp_test_find found no %s with the name \"%s\". Candidates:", role_names[search->role],
                search->name);
    } else {
        emp_log(EMP_LOG_ERROR, "emp_test_find found %u %s with the name \"%s\". Use a smaller root. Candidates:",
                (unsigned int)search->match_count, role_names[search->role], search->name);
    }
    lv_obj_update_layout(root); /* A new widget has no position before this. */
    lv_obj_tree_walk(root, log_candidate, search);
    if (search->candidate_count == 0U) {
        emp_log(EMP_LOG_ERROR, "  none");
    } else if (search->candidate_count > CANDIDATES_MAX) {
        emp_log(EMP_LOG_ERROR, "  and %u more", (unsigned int)(search->candidate_count - CANDIDATES_MAX));
    }
}

lv_obj_t *emp_test_find(lv_obj_t *root, emp_role_t role, const char *name)
{
    if (root == NULL || name == NULL || role == EMP_ROLE_NONE || (uint32_t)role >= (uint32_t)ROLE_COUNT) {
        emp_log(EMP_LOG_ERROR, "emp_test_find needs a root, a role and a name.");
        return NULL;
    }
    search_t search = {.role = role, .name = name};
    lv_obj_tree_walk(root, count_match, &search);
    if (search.match_count != 1U) {
        log_candidates(root, &search);
        return NULL;
    }
    return search.match;
}
