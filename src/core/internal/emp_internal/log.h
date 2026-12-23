/* Writes log messages. */

#ifndef EMP_INTERNAL_LOG_H
#define EMP_INTERNAL_LOG_H

#include <empennage/log.h>

/* GCC and Clang compare the arguments with the format. MSVC has no such attribute. Clang for the MSVC libraries does not
 * define __GNUC__. */
#if defined(__GNUC__) || defined(__clang__)
#define EMP_PRINTF_ARGUMENTS __attribute__((format(printf, 2, 3)))
#else
#define EMP_PRINTF_ARGUMENTS
#endif

/* Sends a message to the log function of the app. The format is that of printf. Call it on the UI thread only. */
void emp_log(emp_log_level_t level, const char *format, ...) EMP_PRINTF_ARGUMENTS;

/* For tests: also sends each message to fn, before the log function of the app. NULL selects none.
 * fn runs on the UI thread only, as each log function, because only the UI thread calls emp_log. If a library calls
 * back on a different thread, for example the Vulkan validation layers, its module gives the message to the UI thread
 * first. */
void emp_log_watch(emp_log_fn_t fn, void *user_data);

#endif
