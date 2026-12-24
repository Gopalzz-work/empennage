/* Reads a theme file again after each change.
 *
 * An LVGL timer looks at the size and the times of the file. It does not open the file, and the event loop waits
 * between two looks. After a change, the timer waits until the file stays the same from one look to the next one,
 * because an editor can write a file in several steps. It compares the state of the file again after the read. */

#include <emp_internal/core.h>
#include <emp_internal/file.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <empennage/devtools.h>
#include <empennage/limits.h>
#include <empennage/theme.h>
#include <empennage/theme_file.h>

#include <lvgl.h>
#include <stdbool.h>
#include <string.h>

enum {
    LOOK_PERIOD = 200,   /* milliseconds */
    FILE_PATH_MAX = 320, /* A log message has space for the path and the error. */
    FIRST_READS_MAX = 3
};

typedef struct theme_watch {
    char path[FILE_PATH_MAX];
    emp_theme_t base; /* the theme that was active before the watch */
    emp_file_state_t state;
    bool has_change;  /* The app does not use the last version of the file yet. */
    bool is_reported; /* The log contains the reason why the watch cannot read the file. */
} theme_watch_t;

static theme_watch_t watch;

static bool is_equal(emp_file_state_t first, emp_file_state_t second)
{
    return first.exists == second.exists && first.size == second.size && first.modify_time == second.modify_time &&
           first.create_time == second.create_time;
}

/* Returns the timer of the watch, or NULL. emp_stop deletes all timers, thus a pointer to the timer can be wrong. */
static lv_timer_t *find_timer(void)
{
    lv_timer_t *timer = lv_timer_get_next(NULL);
    while (timer != NULL && lv_timer_get_user_data(timer) != &watch) {
        timer = lv_timer_get_next(timer);
    }
    return timer;
}

/* --- Read --- */

static emp_result_t use_text(const char *path, const char *text, size_t length, const emp_theme_t *base)
{
    emp_theme_t theme = {.name = path, .base = base};
    emp_theme_error_t error;
    const emp_result_t result = emp_theme_parse(text, length, &theme, &error);
    if (result != EMP_OK) {
        emp_log(EMP_LOG_ERROR, "%s:%u:%u: %s The theme does not change.", path, (unsigned int)error.line,
                (unsigned int)error.column, error.message);
        return result;
    }
    return emp_theme_set(&theme);
}

/* Reads the file and sets the theme. If the state of the file is different after the read, some program writes it now.
 * The theme then does not change, and state receives the new state. */
static emp_result_t use_file(const char *path, const emp_theme_t *base, emp_file_state_t *state, bool *is_stable)
{
    *is_stable = true;
    char *text = emp_alloc(EMP_THEME_FILE_MAX);
    if (text == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    size_t length = 0;
    emp_result_t result = emp_file_read(path, text, EMP_THEME_FILE_MAX, &length);
    const emp_file_state_t new_state = emp_file_state(path);
    if (!is_equal(*state, new_state)) {
        *state = new_state;
        *is_stable = false;
    } else if (result == EMP_ERROR_LIMIT_REACHED) {
        emp_log(EMP_LOG_ERROR, "%s: The file is larger than %d bytes. The theme does not change.", path,
                (int)EMP_THEME_FILE_MAX);
    } else if (result == EMP_OK) {
        result = use_text(path, text, length, base);
    }
    emp_free(text);
    return result;
}

/* --- Watch --- */

static void look(lv_timer_t *timer)
{
    (void)timer;
    const emp_file_state_t state = emp_file_state(watch.path);
    if (!is_equal(state, watch.state)) {
        watch.state = state;
        watch.has_change = true;
        watch.is_reported = false;
        return; /* The next look shows if the file stays the same. */
    }
    if (!watch.has_change) {
        return;
    }
    bool is_stable = true;
    const emp_result_t result =
        state.exists ? use_file(watch.path, &watch.base, &watch.state, &is_stable) : EMP_ERROR_FILE;
    if (!is_stable) {
        return;
    }
    /* A program that writes the file can lock it, and the memory can be full for a short time. The next look tries again. */
    watch.has_change = result == EMP_ERROR_FILE || result == EMP_ERROR_OUT_OF_MEMORY;
    if (watch.has_change && !watch.is_reported) {
        emp_log(EMP_LOG_WARNING, "The watch cannot use the theme file %s: %s. It tries again.", watch.path,
                emp_result_text(result));
        watch.is_reported = true;
    }
}

/* Fills next and sets the theme of the file. After an error, the theme does not change. */
static emp_result_t read_first(const char *path, theme_watch_t *next)
{
    *next = (theme_watch_t){.base = {.name = "the theme before the watch", .tokens = *emp_theme_tokens()}};
    (void)memcpy(next->path, path, strlen(path) + 1U);
    next->state = emp_file_state(path);
    emp_result_t result = EMP_ERROR_FILE;
    bool is_stable = false;
    for (size_t i = 0; i < FIRST_READS_MAX && next->state.exists && !is_stable; i++) {
        result = use_file(next->path, &next->base, &next->state, &is_stable);
    }
    result = is_stable ? result : EMP_ERROR_FILE;
    if (result == EMP_ERROR_FILE) {
        emp_log(EMP_LOG_ERROR, "The system cannot read the theme file %s.", path);
    }
    return result;
}

emp_result_t emp_theme_watch(const char *path)
{
    emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (path == NULL || path[0] == '\0' || strlen(path) >= FILE_PATH_MAX) {
        emp_log(EMP_LOG_ERROR, "emp_theme_watch needs a path with 1 to %d bytes.", (int)FILE_PATH_MAX - 1);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    /* The timer is the first step, because the new theme must be the last one. */
    lv_timer_t *old_timer = find_timer();
    lv_timer_t *timer = old_timer != NULL ? old_timer : lv_timer_create(look, LOOK_PERIOD, &watch);
    if (timer == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    theme_watch_t next;
    result = read_first(path, &next);
    if (result == EMP_OK) {
        watch = next; /* The new watch replaces the old one only if the file is correct. */
    } else if (old_timer == NULL) {
        lv_timer_delete(timer);
    }
    return result;
}

emp_result_t emp_theme_unwatch(void)
{
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    lv_timer_t *timer = find_timer();
    if (timer != NULL) {
        lv_timer_delete(timer);
    }
    return EMP_OK;
}
