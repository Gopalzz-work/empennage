/* A thread, and the functions that it needs to wait. Only the MCP server uses them. */

#ifndef EMP_INTERNAL_THREAD_H
#define EMP_INTERNAL_THREAD_H

#include <stdint.h>

typedef struct emp_thread emp_thread_t;

/* Runs fn(data) on a new thread. Returns NULL after an error. The caller must call emp_thread_join before emp_stop ends,
 * because SDL3 supplies the thread. */
emp_thread_t *emp_thread_start(const char *name, void (*fn)(void *data), void *data);

/* Waits for the end of the thread. thread can be NULL. */
void emp_thread_join(emp_thread_t *thread);

/* A lock for shared data, and a signal that this data changed. */
typedef struct emp_monitor emp_monitor_t;

/* Returns NULL if there is no memory. */
emp_monitor_t *emp_monitor_create(void);

/* No thread uses the monitor any more. monitor can be NULL. */
void emp_monitor_destroy(emp_monitor_t *monitor);

void emp_monitor_lock(emp_monitor_t *monitor);
void emp_monitor_unlock(emp_monitor_t *monitor);

/* Releases the lock, waits for emp_monitor_signal or the end of the time, and takes the lock again. It can also return
 * earlier, thus the caller looks at its data in a loop. */
void emp_monitor_wait(emp_monitor_t *monitor, uint32_t milliseconds);

/* Wakes all threads that wait. The caller has the lock. */
void emp_monitor_signal(emp_monitor_t *monitor);

/* The functions below also work in a program that does not start SDL3. */

/* Returns milliseconds from a fixed time. The value never decreases. */
uint64_t emp_time_now(void);
void emp_time_sleep(uint32_t milliseconds);

#endif
