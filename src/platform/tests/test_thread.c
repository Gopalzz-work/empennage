#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L /* for nanosleep */
#endif

#include "test_thread.h"

#include <empennage/testkit.h>

#include <stddef.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <windows.h>

static unsigned int __stdcall run_thread(void *data)
{
    const emp_test_thread_t *thread = data;
    thread->fn(thread->data);
    return 0;
}

void emp_test_thread_start(emp_test_thread_t *thread, emp_test_thread_fn_t fn, void *data)
{
    *thread = (emp_test_thread_t){.fn = fn, .data = data};
    thread->handle = _beginthreadex(NULL, 0, run_thread, thread, 0, NULL);
    emp_check(thread->handle != 0U, "a thread starts");
}

void emp_test_thread_join(emp_test_thread_t *thread)
{
    HANDLE handle = (HANDLE)thread->handle;
    emp_check(WaitForSingleObject(handle, INFINITE) == WAIT_OBJECT_0 && CloseHandle(handle) != 0, "a thread ends");
}

void emp_test_thread_sleep(void)
{
    Sleep(1);
}
#else
#include <pthread.h>
#include <time.h>

static void *run_thread(void *data)
{
    const emp_test_thread_t *thread = data;
    thread->fn(thread->data);
    return NULL;
}

void emp_test_thread_start(emp_test_thread_t *thread, emp_test_thread_fn_t fn, void *data)
{
    *thread = (emp_test_thread_t){.fn = fn, .data = data};
    pthread_t handle;
    emp_check(pthread_create(&handle, NULL, run_thread, thread) == 0, "a thread starts");
    thread->handle = (uintptr_t)handle;
}

void emp_test_thread_join(emp_test_thread_t *thread)
{
    emp_check(pthread_join((pthread_t)thread->handle, NULL) == 0, "a thread ends");
}

void emp_test_thread_sleep(void)
{
    const struct timespec time = {.tv_nsec = 1000000};
    (void)nanosleep(&time, NULL); /* A shorter time is not an error. */
}
#endif
