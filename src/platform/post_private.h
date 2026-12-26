/* The UI thread end of the message queue. Only the sources of the platform module use it. */

#ifndef EMP_POST_PRIVATE_H
#define EMP_POST_PRIVATE_H

#include <stdbool.h>

/* Returns true if a message waits. If the result is false, the next message calls wake of the window system. Thus the
 * event loop can wait if it calls this function first. */
bool emp_messages_waiting(void);

/* Returns false before the end of emp_start, and while emp_stop runs. */
bool emp_messages_open(void);

/* Handles the messages that wait now. Messages that arrive during the call stay for the next call. Thus a handler that
 * sends a message each time cannot stop the event loop. */
void emp_messages_handle(void);

/* Closes the queue, then handles all accepted messages. After this call, no thread uses the window system. */
void emp_messages_finish(void);

#endif
