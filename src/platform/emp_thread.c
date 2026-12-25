#include <emp_internal/memory.h>
#include <emp_internal/thread.h>

#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_timer.h>

#include <stddef.h>

struct emp_thread {
    void (*fn)(void *data);
    void *data;
    SDL_Thread *handle;
};

struct emp_monitor {
    SDL_Mutex *mutex;
    SDL_Condition *condition;
};

static int SDLCALL run_thread(void *data)
{
    const emp_thread_t *thread = data;
    thread->fn(thread->data);
    return 0;
}

emp_thread_t *emp_thread_start(const char *name, void (*fn)(void *data), void *data)
{
    emp_thread_t *thread = emp_alloc_zeroed(1, sizeof(*thread));
    if (thread == NULL) {
        return NULL;
    }
    thread->fn = fn;
    thread->data = data;
    thread->handle = SDL_CreateThread(run_thread, name, thread);
    if (thread->handle == NULL) {
        emp_free(thread);
        return NULL;
    }
    return thread;
}

void emp_thread_join(emp_thread_t *thread)
{
    if (thread != NULL) {
        SDL_WaitThread(thread->handle, NULL);
        emp_free(thread);
    }
}

emp_monitor_t *emp_monitor_create(void)
{
    emp_monitor_t *monitor = emp_alloc_zeroed(1, sizeof(*monitor));
    if (monitor == NULL) {
        return NULL;
    }
    monitor->mutex = SDL_CreateMutex();
    monitor->condition = SDL_CreateCondition();
    if (monitor->mutex == NULL || monitor->condition == NULL) {
        emp_monitor_destroy(monitor);
        return NULL;
    }
    return monitor;
}

void emp_monitor_destroy(emp_monitor_t *monitor)
{
    if (monitor != NULL) {
        SDL_DestroyCondition(monitor->condition);
        SDL_DestroyMutex(monitor->mutex);
        emp_free(monitor);
    }
}

void emp_monitor_lock(emp_monitor_t *monitor)
{
    SDL_LockMutex(monitor->mutex);
}

void emp_monitor_unlock(emp_monitor_t *monitor)
{
    SDL_UnlockMutex(monitor->mutex);
}

void emp_monitor_wait(emp_monitor_t *monitor, uint32_t milliseconds)
{
    /* The caller looks at its data and at the time, thus the result has no use. */
    (void)SDL_WaitConditionTimeout(monitor->condition, monitor->mutex, (Sint32)milliseconds);
}

void emp_monitor_signal(emp_monitor_t *monitor)
{
    SDL_BroadcastCondition(monitor->condition);
}

uint64_t emp_time_now(void)
{
    /* SDL_GetTicks needs the start of SDL3. */
    return SDL_GetPerformanceCounter() / (SDL_GetPerformanceFrequency() / 1000U);
}

void emp_time_sleep(uint32_t milliseconds)
{
    SDL_Delay(milliseconds);
}
