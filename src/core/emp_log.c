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

static emp_log_fn_t watch_fn;
static void *watch_user_data;

static bool failure_has_fallback;

void emp_log_set(emp_log_fn_t fn, void *user_data)
{
    log_fn = fn != NULL ? fn : print_message;
    log_user_data = user_data;
}

void emp_log_watch(emp_log_fn_t fn, void *user_data)
{
    watch_fn = fn;
    watch_user_data = user_data;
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
    if (watch_fn != NULL) {
        watch_fn(level, text, watch_user_data);
    }
    log_fn(level, text, log_user_data);
}
