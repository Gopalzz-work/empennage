/* Messages from other threads to the UI thread. */

#ifndef EMPENNAGE_POST_H
#define EMPENNAGE_POST_H

#include <empennage/core.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Handles a message on the UI thread. It can use all functions of Empennage and LVGL. */
typedef void (*emp_message_fn_t)(void *data);

/* Sends a message to the UI thread. Each thread can call this function at the same time.
 * - The UI thread calls fn(data) one time for each accepted message. Messages of one thread keep their order.
 * - emp_stop handles the messages that wait. Thus fn can release the data.
 * Returns EMP_ERROR_QUEUE_FULL if EMP_MESSAGES_MAX messages wait, and EMP_ERROR_NOT_STARTED before emp_start and during
 * emp_stop. After an error, fn is not called and the data still belongs to the caller. */
emp_result_t emp_post(emp_message_fn_t fn, void *data);

#ifdef __cplusplus
}
#endif

#endif
