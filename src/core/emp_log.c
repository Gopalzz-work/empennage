#include <emp_internal/log.h>
#include <empennage/limits.h>

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

static const char *const level_names[] = {
    [EMP_LOG_DEBUG] = "debug",
    [EMP_LOG_INFO] = "info",
    [EMP_LOG_WARNING] = "warning",
    [EMP_LOG_ERROR] = "error",
};

static void print_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level >= EMP_LOG_WARNING) {
        (void)fprintf(stderr, "Empennage %s: %s\n", level_names[level], message);
    }
}

static emp_log_fn_t log_fn = print_message;
static void *log_user_data;

typedef struct watch {
    emp_log_fn_t fn; /* NULL: the place is free. */
    void *user_data;
} watch_t;

static watch_t watches[EMP_LOG_WATCHES_MAX];

static bool failure_has_fallback;

void emp_log_set(emp_log_fn_t fn, void *user_data)
{
    log_fn = fn != NULL ? fn : print_message;
    log_user_data = user_data;
}

bool emp_log_watch(emp_log_fn_t fn, void *user_data)
{
    watch_t *place = NULL;
    for (size_t i = 0; i < EMP_LOG_WATCHES_MAX; i++) {
        if (watches[i].fn == fn && watches[i].user_data == user_data) {
            return true;
        }
        if (watches[i].fn == NULL && place == NULL) {
            place = &watches[i];
        }
    }
    if (place == NULL) {
        return false;
    }
    *place = (watch_t){.fn = fn, .user_data = user_data};
    return true;
}

void emp_log_unwatch(emp_log_fn_t fn, const void *user_data)
{
    for (size_t i = 0; i < EMP_LOG_WATCHES_MAX; i++) {
        if (fn == NULL || (watches[i].fn == fn && watches[i].user_data == user_data)) {
            watches[i] = (watch_t){0};
        }
    }
}

void emp_log_set_fallback(bool has_fallback)
{
    failure_has_fallback = has_fallback;
}

emp_log_level_t emp_log_failure_level(void)
{
    return failure_has_fallback ? EMP_LOG_INFO : EMP_LOG_ERROR;
}

void emp_log(emp_log_level_t level, const char *format, ...)
{
    char message[EMP_LOG_MESSAGE_MAX];
    va_list arguments;
    va_start(arguments, format);
    const int length = vsnprintf(message, sizeof(message), format, arguments);
    va_end(arguments);
    const char *text = length >= 0 ? message : format;
    for (size_t i = 0; i < EMP_LOG_WATCHES_MAX; i++) {
        if (watches[i].fn != NULL) {
            watches[i].fn(level, text, watches[i].user_data);
        }
    }
    log_fn(level, text, log_user_data);
}
