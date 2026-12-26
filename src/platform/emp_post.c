/* The message queue. Each thread adds messages, and only the UI thread removes them.
 *
 * A lock of the operating system protects the queue: SRWLOCK on Windows and pthread_mutex_t on other systems.
 * - Both have a static start value and need no end. Thus emp_post is safe before emp_start, after emp_stop and during
 *   both. A mutex of SDL3 needs a function call to make it, and a late emp_post could use it after its end.
 * - They work with MSVC, GCC and Clang. MSVC has C11 atomics only behind an experimental option, and not all systems
 *   have <threads.h>. The thread sanitizer knows pthread_mutex_t.
 * - The spin lock of SDL3 also has a static start value. But on Windows a thread that waits for it gets a timer from
 *   SDL3, and SDL3 releases this timer only for its own threads.
 * A queue without a lock is not faster here: a message also wakes the event loop, and SDL3 locks its own queue then. */

#include "post_private.h"
#include "window_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/platform.h>
#include <empennage/limits.h>
#include <empennage/post.h>

#include <SDL3/SDL_timer.h>

#include <stddef.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct message {
    emp_message_fn_t fn;
    void *data;
} message_t;

/* A ring: the messages start at first and continue at the start of the array. */
typedef struct queue {
    message_t messages[EMP_MESSAGES_MAX];
    size_t first;
    size_t count;
    bool open;
    unsigned int waking_threads; /* These threads are in wake now. The window system must not stop. */
    void (*wake)(void);
} queue_t;

static queue_t queue;

/* --- The lock for all members of queue --- */

#if defined(_WIN32)
static SRWLOCK queue_lock = SRWLOCK_INIT;

static void lock_queue(void)
{
    AcquireSRWLockExclusive(&queue_lock);
}

static void unlock_queue(void)
{
    ReleaseSRWLockExclusive(&queue_lock);
}
#else
static pthread_mutex_t queue_lock = PTHREAD_MUTEX_INITIALIZER;

static void lock_queue(void)
{
    (void)pthread_mutex_lock(&queue_lock); /* It cannot fail for a valid mutex of this type. */
}

static void unlock_queue(void)
{
    (void)pthread_mutex_unlock(&queue_lock);
}
#endif

/* --- The queue --- */

void emp_platform_accept_messages(void)
{
    const emp_window_system_t *system = emp_platform_window_system();
    emp_assert(!emp_messages_waiting(), "The last emp_stop handled all messages.");
    lock_queue();
    queue.wake = system->wake;
    queue.open = true;
    unlock_queue();
}

/* The caller holds the lock. If the UI thread can wait for this message, wake receives the function that wakes it,
 * and the caller must call end_wake after it. */
static emp_result_t add_message(const message_t *message, void (**wake)(void))
{
    if (!queue.open) {
        return EMP_ERROR_NOT_STARTED;
    }
    if (queue.count == EMP_MESSAGES_MAX) {
        return EMP_ERROR_QUEUE_FULL;
    }
    if (queue.count == 0U) { /* The event loop does not wait if a different message waits already. */
        *wake = queue.wake;
        queue.waking_threads++;
    }
    queue.messages[(queue.first + queue.count) % EMP_MESSAGES_MAX] = *message;
    queue.count++;
    return EMP_OK;
}

static void end_wake(void)
{
    lock_queue();
    queue.waking_threads--;
    unlock_queue();
}

emp_result_t emp_post(emp_message_fn_t fn, void *data)
{
    if (fn == NULL) {
        return EMP_ERROR_INVALID_ARGUMENT; /* Only the UI thread can write to the log. */
    }
    const message_t message = {.fn = fn, .data = data};
    void (*wake)(void) = NULL;
    lock_queue();
    const emp_result_t result = add_message(&message, &wake);
    unlock_queue();
    if (wake != NULL) {
        wake(); /* It can wait for the event queue of SDL3. The UI thread must not wait for this lock then. */
        end_wake();
    }
    return result;
}

static size_t message_count(void)
{
    lock_queue();
    const size_t count = queue.count;
    unlock_queue();
    return count;
}

bool emp_messages_waiting(void)
{
    return message_count() > 0U;
}

bool emp_messages_open(void)
{
    lock_queue();
    const bool open = queue.open;
    unlock_queue();
    return open;
}

static bool take_message(message_t *message)
{
    lock_queue();
    const bool taken = queue.count > 0U;
    if (taken) {
        *message = queue.messages[queue.first];
        queue.first = (queue.first + 1U) % EMP_MESSAGES_MAX;
        queue.count--;
    }
    unlock_queue();
    return taken;
}

void emp_messages_handle(void)
{
    const size_t count = message_count();
    message_t message;
    for (size_t i = 0; i < count && take_message(&message); i++) {
        message.fn(message.data);
    }
}

/* Returns true if a thread uses the window system. */
static bool any_thread_wakes(void)
{
    lock_queue();
    const bool wakes = queue.waking_threads > 0U;
    unlock_queue();
    return wakes;
}

void emp_messages_finish(void)
{
    lock_queue();
    queue.open = false;
    unlock_queue();
    /* The loop has no limit (docs/code-rules.md), because wake must not use SDL3 after its stop. It ends: a closed queue starts no
     * new wake, and wake does not wait for the UI thread. */
    while (any_thread_wakes()) {
        SDL_Delay(1);
    }
    emp_messages_handle(); /* The queue is closed, thus these are all messages. */
}
