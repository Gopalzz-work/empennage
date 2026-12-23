/* Threads send messages to the UI thread of a windowless app. */

#include "../post_private.h"
#include "test_thread.h"

#include <emp_internal/platform.h>
#include <empennage/empennage.h>
#include <empennage/limits.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stddef.h>

enum {
    SENDERS = 4,
    MESSAGES_PER_SENDER = 3000, /* Together more than the queue can hold */
    STOP_ROUNDS = 25,
    FAILURES_MAX = 30000, /* A sender waits for one millisecond after each one. Only an error reaches the limit. */
    SLOW_WAKE_TIME = 50,  /* milliseconds */
    TIME_LIMIT = 30000    /* milliseconds. Only an error reaches it. */
};

static SDL_ThreadID ui_thread;

/* --- Messages with a number --- */

typedef struct sender sender_t;

typedef struct numbered_message {
    sender_t *sender;
    unsigned int number;
} numbered_message_t;

/* The UI thread does not read sent before the thread ends. */
struct sender {
    numbered_message_t messages[MESSAGES_PER_SENDER];
    unsigned int sent;
    unsigned int handled;
    unsigned int failures;
    bool wrong_order;
    bool wrong_thread;
    bool failed;
};

static sender_t senders[SENDERS];

static void handle_number(void *data)
{
    const numbered_message_t *message = data;
    sender_t *sender = message->sender;
    sender->wrong_order = sender->wrong_order || message->number != sender->handled;
    sender->wrong_thread = sender->wrong_thread || SDL_GetCurrentThreadID() != ui_thread;
    sender->handled++;
}

/* Sends the next message. The senders call no function of SDL3, because emp_stop also stops SDL3. */
static emp_result_t send_number(sender_t *sender)
{
    numbered_message_t *message = &sender->messages[sender->sent];
    *message = (numbered_message_t){.sender = sender, .number = sender->sent};
    const emp_result_t result = emp_post(handle_number, message);
    if (result == EMP_OK) {
        sender->sent++;
    } else {
        sender->failures++;
        emp_test_thread_sleep();
    }
    return result;
}

static void send_all(void *data)
{
    sender_t *sender = data;
    while (sender->sent < MESSAGES_PER_SENDER && !sender->failed) {
        const emp_result_t result = send_number(sender);
        /* A full queue is not an error here: the sender tries again. */
        sender->failed = (result != EMP_OK && result != EMP_ERROR_QUEUE_FULL) || sender->failures > FAILURES_MAX;
    }
}

static void check_sender(const sender_t *sender)
{
    emp_check(!sender->wrong_order, "the messages of one thread keep their order");
    emp_check(!sender->wrong_thread, "the UI thread handles the messages");
    emp_check(!sender->failed, "a thread gets no other error than a full queue");
}

static void check_several_threads(void)
{
    emp_test_thread_t threads[SENDERS];
    for (size_t i = 0; i < SENDERS; i++) {
        senders[i] = (sender_t){0};
        emp_test_thread_start(&threads[i], send_all, &senders[i]);
    }
    const uint64_t start_time = SDL_GetTicks();
    unsigned int handled = 0;
    while (handled < SENDERS * MESSAGES_PER_SENDER && SDL_GetTicks() - start_time < TIME_LIMIT) {
        emp_check(emp_test_run(0) == EMP_OK, "the app runs");
        handled = 0;
        for (size_t i = 0; i < SENDERS; i++) {
            handled += senders[i].handled;
        }
    }
    for (size_t i = 0; i < SENDERS; i++) {
        emp_test_thread_join(&threads[i]);
        check_sender(&senders[i]);
        emp_check(senders[i].handled == MESSAGES_PER_SENDER, "the UI thread handles each message one time");
    }
}

/* --- A full queue --- */

static void count_message(void *data)
{
    unsigned int *count = data;
    (*count)++;
}

static void check_full_queue(void)
{
    unsigned int count = 0;
    unsigned int accepted = 0;
    for (unsigned int i = 0; i < EMP_MESSAGES_MAX; i++) {
        accepted += emp_post(count_message, &count) == EMP_OK ? 1U : 0U;
    }
    emp_check(accepted == EMP_MESSAGES_MAX, "the queue accepts EMP_MESSAGES_MAX messages");
    unsigned int refused_count = 0;
    emp_check(emp_post(count_message, &refused_count) == EMP_ERROR_QUEUE_FULL, "a full queue returns an error");
    emp_check(count == 0U, "emp_post does not call the handler");
    emp_check(emp_test_run(0) == EMP_OK && count == EMP_MESSAGES_MAX, "a full queue loses no accepted message");
    emp_check(refused_count == 0U, "a refused message is not handled");
    emp_check(emp_post(count_message, &count) == EMP_OK, "the queue has space again");
    emp_check(emp_test_run(0) == EMP_OK && count == EMP_MESSAGES_MAX + 1U, "the new message is handled");
}

/* --- Handlers that change the app --- */

typedef struct chain {
    unsigned int handled;
    emp_result_t last_result;
} chain_t;

/* Each message sends the next one. */
static void continue_chain(void *data)
{
    chain_t *chain = data;
    chain->handled++;
    chain->last_result = emp_post(continue_chain, chain);
}

static void close_window(void *data)
{
    emp_window_t *window = data;
    emp_check(emp_window_close(window) == EMP_OK, "a handler can close a window");
    emp_check(emp_window_screen(window) == NULL, "the app cannot use the window after that");
}

static void check_close_window(void)
{
    emp_window_t *window = NULL;
    unsigned int count = 0;
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a second window opens");
    emp_check(emp_post(close_window, window) == EMP_OK, "the message is accepted");
    emp_check(emp_post(count_message, &count) == EMP_OK, "the next message is accepted");
    emp_check(emp_test_run(20) == EMP_OK, "the app runs without the window");
    emp_check(count == 1U, "the message after a closed window is handled");
    emp_check(emp_window_close(window) == EMP_ERROR_INVALID_ARGUMENT, "the window is closed");
}

/* --- The end of the queue --- */

static void use_widget(void *data)
{
    lv_obj_t *label = data;
    emp_check(lv_obj_is_valid(label), "the widgets exist while emp_stop handles the messages");
    lv_label_set_text(label, "changed");
    emp_check(lv_obj_get_screen(label) == emp_test_screen(), "the window is open while emp_stop handles the messages");
}

static void check_stop(void)
{
    chain_t chain = {0};
    unsigned int count = 0;
    lv_obj_t *label = lv_label_create(emp_test_screen());
    emp_check(emp_post(continue_chain, &chain) == EMP_OK, "a message can send a message");
    emp_check(emp_test_run(50) == EMP_OK && chain.handled == 5U, "a chain of messages gets one message in each step");
    emp_check(emp_post(use_widget, label) == EMP_OK, "the message is accepted");
    emp_check(emp_post(count_message, &count) == EMP_OK, "the last message is accepted");
    emp_check(emp_test_stop() == EMP_OK, "an endless chain of messages does not stop emp_stop");
    emp_check(count == 1U, "emp_stop handles the messages that wait");
    emp_check(chain.handled == 6U && chain.last_result == EMP_ERROR_NOT_STARTED,
              "a handler that emp_stop runs cannot send a message");
}

/* Sends from a time before emp_start to a time after the start of emp_stop. */
static void send_until_stop(void *data)
{
    sender_t *sender = data;
    bool ended = false;
    while (!ended && sender->sent < MESSAGES_PER_SENDER) {
        const emp_result_t result = send_number(sender);
        sender->failed = sender->failures > FAILURES_MAX ||
                         (result != EMP_OK && result != EMP_ERROR_NOT_STARTED && result != EMP_ERROR_QUEUE_FULL);
        ended = sender->failed || (result == EMP_ERROR_NOT_STARTED && sender->sent > 0U);
    }
}

static void check_stop_round(void)
{
    emp_test_thread_t threads[SENDERS];
    for (size_t i = 0; i < SENDERS; i++) {
        senders[i] = (sender_t){0};
        emp_test_thread_start(&threads[i], send_until_stop, &senders[i]);
    }
    /* This app uses the event queue of SDL3, as an app with a window. A late message must not use it after its end. */
    emp_check(emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE}) == EMP_OK, "the app starts");
    const uint64_t start_time = SDL_GetTicks();
    bool all_send = false;
    while (!all_send && SDL_GetTicks() - start_time < TIME_LIMIT) {
        emp_check(emp_platform_step(10) == EMP_OK, "the app runs");
        all_send = true;
        for (size_t i = 0; i < SENDERS; i++) {
            all_send = all_send && senders[i].handled > 0U;
        }
    }
    emp_check(emp_stop() == EMP_OK, "the app stops while the threads send messages");
    for (size_t i = 0; i < SENDERS; i++) {
        emp_test_thread_join(&threads[i]);
        check_sender(&senders[i]);
        emp_check(senders[i].sent > 0U && senders[i].handled == senders[i].sent,
                  "the UI thread handles the accepted messages and no others");
    }
}

/* --- A thread that wakes the event loop during emp_stop --- */

static SDL_AtomicInt queue_locked;
static SDL_AtomicInt queue_released;

/* SDL3 locks its event queue while it calls this function. A thread that wakes the event loop then waits for the lock. */
static bool SDLCALL hold_event_queue(void *user_data, SDL_Event *event)
{
    (void)user_data;
    (void)event;
    if (SDL_SetAtomicInt(&queue_locked, 1) == 0) { /* The first event is sufficient. */
        for (int i = 0; i < FAILURES_MAX && !emp_messages_waiting(); i++) {
            emp_test_thread_sleep();
        }
        for (int i = 0; i < SLOW_WAKE_TIME; i++) {
            emp_test_thread_sleep();
        }
        (void)SDL_SetAtomicInt(&queue_released, 1);
    }
    return true;
}

static void lock_event_queue(void *data)
{
    (void)data;
    SDL_FilterEvents(hold_event_queue, NULL);
}

static void check_wake_ended(void *data)
{
    count_message(data);
    emp_check(SDL_GetAtomicInt(&queue_released) == 1, "emp_stop waits until no thread uses SDL3");
}

static void send_one(void *data)
{
    (void)emp_post(check_wake_ended, data); /* The number of handled messages shows if this is an error. */
}

static void check_stop_during_wake(void)
{
    unsigned int count = 0;
    emp_test_thread_t locker;
    emp_test_thread_t sender;
    emp_check(emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE}) == EMP_OK, "the app starts");
    emp_check(SDL_PushEvent(&(SDL_Event){.type = SDL_EVENT_USER}), "SDL3 accepts an event");
    emp_test_thread_start(&locker, lock_event_queue, NULL);
    for (int i = 0; i < FAILURES_MAX && SDL_GetAtomicInt(&queue_locked) == 0; i++) {
        emp_test_thread_sleep();
    }
    emp_test_thread_start(&sender, send_one, &count);
    for (int i = 0; i < FAILURES_MAX && !emp_messages_waiting(); i++) {
        emp_test_thread_sleep();
    }
    emp_check(emp_stop() == EMP_OK && count == 1U, "emp_stop handles the message");
    emp_test_thread_join(&sender);
    emp_test_thread_join(&locker);
}

static void check_closed_queue(const char *description)
{
    unsigned int count = 0;
    emp_check(emp_post(count_message, &count) == EMP_ERROR_NOT_STARTED && count == 0U, description);
}

int main(void)
{
    ui_thread = SDL_GetCurrentThreadID();
    check_closed_queue("a message before emp_start returns an error");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_post(NULL, NULL) == EMP_ERROR_INVALID_ARGUMENT, "a message needs a handler");
    check_several_threads();
    check_full_queue();
    check_close_window();
    check_stop();
    check_closed_queue("a message after emp_stop returns an error");
    for (int round = 0; round < STOP_ROUNDS; round++) {
        check_stop_round();
    }
    check_stop_during_wake();
    return emp_check_exit_code();
}
