/* Start and stop of the core module, and the checks at the start of a public function. */

#ifndef EMP_INTERNAL_CORE_H
#define EMP_INTERNAL_CORE_H

#include <empennage/core.h>
#include <stdbool.h>

/* Starts LVGL. The thread that calls it becomes the UI thread. Only emp_start calls it. */
emp_result_t emp_core_start(const emp_config_t *config);

/* Stops LVGL. Only emp_stop and emp_start call it. */
void emp_core_stop(void);

/* While Empennage starts or stops, only some of its modules run, and the log function of the app can call public functions.
 * emp_start sets the value to true after the start of all modules, and emp_stop sets it to false after the last widget. */
void emp_core_accept_calls(bool accepts);

/* Each public function that uses the UI calls this function first and returns its error.
 * Returns EMP_ERROR_NOT_STARTED if not all modules run, and EMP_ERROR_WRONG_THREAD on a different thread. In a debug build,
 * the wrong thread is also an assertion. */
emp_result_t emp_check_ui_call(void);

/* Sets the value that emp_last_error returns. A create function calls it before it returns NULL. On a different thread than the UI
 * thread, it has no effect. */
void emp_error_set(emp_result_t error);

#endif
