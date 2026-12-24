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
 * - A message that fn sends runs in the next step of the event loop. Thus the app continues to draw.
 * - The queue opens at the end of emp_start. emp_stop first closes the queue, then handles all accepted messages, then
 *   closes the windows. Thus fn can always use its widgets and release the data. If a callback calls emp_stop, this
 *   starts after the current step of the event loop, and until then the queue is open.
 * - fn can wait for the end of the thread that sent the message.
 * Returns EMP_ERROR_QUEUE_FULL if EMP_MESSAGES_MAX messages wait, EMP_ERROR_NOT_STARTED if the queue is not open, and
 * EMP_ERROR_INVALID_ARGUMENT if fn is NULL. A handler that emp_stop runs also gets EMP_ERROR_NOT_STARTED. After an
 * error, fn is not called and the data still belongs to the caller. */
emp_result_t emp_post(emp_message_fn_t fn, void *data);

#ifdef __cplusplus
}
#endif

#endif
