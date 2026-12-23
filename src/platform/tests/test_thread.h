/* Threads of the operating system for tests. A thread of SDL3 cannot live longer than SDL3, thus SDL_WaitThread does not
 * wait for a thread that runs during emp_stop. */

#ifndef EMP_TEST_THREAD_H
#define EMP_TEST_THREAD_H

#include <stdint.h>

typedef void (*emp_test_thread_fn_t)(void *data);

typedef struct emp_test_thread {
    emp_test_thread_fn_t fn;
    void *data;
    uintptr_t handle;
} emp_test_thread_t;

/* Runs fn(data) on a new thread. The caller must call emp_test_thread_join, and thread stays valid until then. */
void emp_test_thread_start(emp_test_thread_t *thread, emp_test_thread_fn_t fn, void *data);

/* Waits for the end of the thread. */
void emp_test_thread_join(emp_test_thread_t *thread);

/* Waits for approximately one millisecond. Each thread can call it. */
void emp_test_thread_sleep(void);

#endif
