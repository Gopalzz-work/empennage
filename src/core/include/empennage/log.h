/* The log messages of Empennage. */

#ifndef EMPENNAGE_LOG_H
#define EMPENNAGE_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum emp_log_level {
    EMP_LOG_DEBUG,
    EMP_LOG_INFO,
    EMP_LOG_WARNING, /* The app continues, but something is not as the app asked. */
    EMP_LOG_ERROR
} emp_log_level_t;

/* Receives one message without a line end. The text is valid only during the call. */
typedef void (*emp_log_fn_t)(emp_log_level_t level, const char *message, void *user_data);

/* Replaces the log function. The app can call it before emp_start, and emp_stop does not change it.
 * emp_start and emp_stop also write messages. The other functions of Empennage then return EMP_ERROR_NOT_STARTED.
 * Empennage calls the function on the UI thread. NULL selects the default function, which prints warnings and errors
 * to stderr. */
void emp_log_set(emp_log_fn_t fn, void *user_data);

#ifdef __cplusplus
}
#endif

#endif
