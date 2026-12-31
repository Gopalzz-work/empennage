/* A second thread acts as the program empennage_mcp. */

#include "../../platform/tests/socket_folder.h"
#include "../../platform/tests/test_thread.h"
#include "../message_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/local_socket.h>
#include <emp_internal/memory.h>
#include <emp_internal/thread.h>
#include <empennage/empennage.h>
#include <empennage/mcp.h>
#include <empennage/testkit.h>

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_thread.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    ANSWER_SIZE = 16384,
    WAIT = 20000,     /* milliseconds */
    STEPS_MAX = 20000 /* of one millisecond or more */
};

typedef struct client {
    const char *message; /* NULL: the client sends nothing. */
    char app[128];       /* the first message of the app */
    char answer[ANSWER_SIZE];
    emp_socket_result_t result;
    SDL_AtomicInt is_sent;
    SDL_AtomicInt is_done;
} client_t;

static bool receive(const emp_local_socket_t *socket, char *buffer, size_t size, emp_socket_result_t *result)
{
    char *text = NULL;
    size_t length = 0;
    *result = emp_local_socket_receive(socket, 1024U * 1024U, (emp_socket_wait_t){.milliseconds = WAIT}, &text, &length);
    (void)snprintf(buffer, size, "%s", text != NULL ? text : "");
    emp_free(text);
    return *result == EMP_SOCKET_OK;
}

static void run_client(void *data)
{
    client_t *client = data;
    emp_local_socket_t socket;
    client->result = emp_local_socket_connect(emp_process_number(), &socket);
    if (client->result == EMP_SOCKET_OK && receive(&socket, client->app, sizeof(client->app), &client->result) &&
        client->message != NULL) {
        client->result = emp_local_socket_send(&socket, client->message, strlen(client->message),
                                               (emp_socket_wait_t){.milliseconds = WAIT});
        (void)SDL_SetAtomicInt(&client->is_sent, 1);
        if (client->result == EMP_SOCKET_OK) {
            (void)receive(&socket, client->answer, sizeof(client->answer), &client->result);
        }
    }
    emp_local_socket_close(&socket);
    SDL_CleanupTLS(); /* SDL3 does this only for its own threads. */
    (void)SDL_SetAtomicInt(&client->is_done, 1);
}

static bool has(const client_t *client, const char *text)
{
    const bool found = strstr(client->answer, text) != NULL;
    if (!found) {
        (void)printf("Expected %s, got %s (%d)\n", text, client->answer, (int)client->result);
    }
    return found;
}

/* Runs the app until the client has its answer. */
static void call(client_t *client, const char *message)
{
    *client = (client_t){.message = message};
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, run_client, client);
    for (int i = 0; i < STEPS_MAX && SDL_GetAtomicInt(&client->is_done) == 0; i++) {
        emp_check(emp_test_run(10) == EMP_OK, "the app runs");
        emp_test_thread_sleep();
    }
    emp_test_thread_join(&thread);
}

static void check_calls(client_t *client)
{
    call(client, NULL);
    emp_check(client->result == EMP_SOCKET_OK && strstr(client->app, "\"app\":\"Test \\\"app\\\"\"") != NULL,
              "the app sends its name first");
    call(client, "{\"tool\":\"get_theme\",\"arguments\":{}}\n");
    emp_check(has(client, "{\"result\":{") && has(client, "EMP_BACKGROUND"), "a tool returns its result");
    call(client, "{\"tool\":\"fly\",\"arguments\":{}}\n");
    emp_check(has(client, "{\"error\":\"The app has no tool"), "an error of a tool is an answer");
    call(client, "{\"tool\":\"get_theme\"\n");
    emp_check(has(client, "does not understand"), "invalid JSON is an error");
    call(client, "{\"tool\":\"get_theme\"}\n");
    emp_check(has(client, "does not understand"), "a message without arguments is an error");
}

static void wait_until_sent(client_t *client)
{
    for (int i = 0; i < STEPS_MAX && SDL_GetAtomicInt(&client->is_sent) == 0; i++) {
        emp_test_thread_sleep();
    }
    for (int i = 0; i < 100; i++) { /* The thread of the server reads the message. */
        emp_test_thread_sleep();
    }
}

static void check_blocked_ui_thread(client_t *client)
{
    lv_obj_t *label = emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "Steady"});
    emp_check(label != NULL, "the app has a widget");
    const uint32_t children = lv_obj_get_child_count(emp_test_screen());
    *client = (client_t){.message = "{\"tool\":\"remove_preview\",\"arguments\":{}}\n"};
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, run_client, client);
    emp_test_thread_join(&thread); /* The UI thread handles no message until the client has its answer. */
    emp_check(has(client, "The app does not answer"), "a blocked UI thread is an error for the agent");
    emp_check(emp_test_run(10) == EMP_OK && lv_obj_get_child_count(emp_test_screen()) == children,
              "the UI thread continues and releases the old call");
    call(client, "{\"tool\":\"get_theme\",\"arguments\":{}}\n");
    emp_check(has(client, "{\"result\""), "the next call works");
}

/* Stops the server or the app while a call waits for the UI thread. */
static void check_stop_during_call(client_t *client, emp_result_t (*stop)(void), const char *expected)
{
    *client = (client_t){.message = "{\"tool\":\"get_theme\",\"arguments\":{}}\n"};
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, run_client, client);
    wait_until_sent(client);
    const uint64_t start = emp_time_now();
    emp_check(stop() == EMP_OK && emp_time_now() - start < EMP_MCP_ANSWER_TIME / 2, "the stop ends the wait of the thread");
    emp_test_thread_join(&thread);
    emp_check(expected == NULL ? client->result != EMP_SOCKET_TIME_UP : has(client, expected), "the client does not wait");
}

/* --- A tool that answers later --- */

static bool is_done(client_t *client)
{
    return SDL_GetAtomicInt(&client->is_done) != 0;
}

/* Runs the app for this time of the clock, or until the client has its answer. */
static void run_app(client_t *client, uint32_t milliseconds)
{
    const uint64_t end = emp_time_now() + milliseconds;
    while (!is_done(client) && emp_time_now() < end) {
        emp_check(emp_test_run(1) == EMP_OK, "the app runs");
        emp_test_thread_sleep();
    }
}

static void check_late_answer(client_t *client)
{
    static client_t second;
    *client = (client_t){.message = "{\"tool\":\"wait_for\",\"arguments\":{\"until\":\"exists\",\"name\":\"Ready\"}}\n"};
    second = (client_t){.message = "{\"tool\":\"get_theme\",\"arguments\":{}}\n"};
    emp_test_thread_t thread;
    emp_test_thread_t second_thread;
    emp_test_thread_start(&thread, run_client, client);
    run_app(client, 300);
    emp_test_thread_start(&second_thread, run_client, &second);
    run_app(client, 300);
    emp_check(!is_done(client) && !is_done(&second), "a tool waits while the app runs, and the next call waits for it");
    lv_obj_t *label = emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "Ready"});
    emp_check(label != NULL, "the app shows the result");
    run_app(client, WAIT);
    run_app(&second, WAIT);
    emp_test_thread_join(&thread);
    emp_test_thread_join(&second_thread);
    emp_check(has(client, "condition_true") && has(&second, "EMP_BACKGROUND"), "both calls get their answers");
    lv_obj_delete(label);
}

/* The UI thread is busy when the call arrives. The wait must end before the thread of the server leaves the call. */
static void check_late_start(client_t *client)
{
    *client = (client_t){.message = "{\"tool\":\"wait_for\",\"arguments\":{\"until\":\"exists\",\"name\":\"Ready\"}}\n"};
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, run_client, client);
    wait_until_sent(client);
    const uint64_t end = emp_time_now() + 3000;
    while (emp_time_now() < end) { /* The time limits the loop. */
        emp_test_thread_sleep();
    }
    run_app(client, WAIT);
    emp_test_thread_join(&thread);
    emp_check(has(client, "time_over"), "a busy UI thread makes the wait shorter");
}

/* The UI thread stops while a tool waits, until the thread of the server leaves the call. The next call can also wait. */
static void check_blocked_wait(client_t *client)
{
    *client = (client_t){.message = "{\"tool\":\"wait_for\",\"arguments\":{\"until\":\"exists\",\"name\":\"Ready\"}}\n"};
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, run_client, client);
    run_app(client, 300);
    emp_test_thread_join(&thread);
    emp_check(has(client, "The app does not answer"), "a UI thread that stops during a wait is an error for the agent");
    *client = (client_t){.message = "{\"tool\":\"wait_for\",\"arguments\":{\"until\":\"exists\",\"name\":\"Ready\","
                                    "\"milliseconds\":200}}\n"};
    emp_test_thread_start(&thread, run_client, client);
    wait_until_sent(client); /* The timer of the old call and the message of the new one are ready at the same time. */
    run_app(client, WAIT);
    emp_test_thread_join(&thread);
    emp_check(has(client, "time_over"), "the next call works");
}

/* Stops the server or the app while a tool waits. */
static void check_stop_during_wait(client_t *client, emp_result_t (*stop)(void))
{
    *client = (client_t){.message = "{\"tool\":\"wait_for\",\"arguments\":{\"until\":\"exists\",\"name\":\"Ready\"}}\n"};
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, run_client, client);
    run_app(client, 300);
    const uint64_t start = emp_time_now();
    emp_check(!is_done(client) && stop() == EMP_OK && emp_time_now() - start < EMP_MCP_ANSWER_TIME / 2,
              "the stop ends the wait of the tool");
    emp_test_thread_join(&thread);
    emp_check(client->result != EMP_SOCKET_TIME_UP, "the client does not wait");
}

/* The click of the agent stops the server or the app, as a button "Quit" does. The server is a part of the call. */
static emp_result_t (*stop_function)(void);
static emp_result_t stop_result;

static void stop_from_button(lv_obj_t *button, void *user_data)
{
    (void)button;
    (void)user_data;
    stop_result = stop_function();
}

static void check_stop_by_click(client_t *client, emp_result_t (*stop)(void))
{
    emp_check(emp_mcp_start_with(&(emp_mcp_desc_t){.name = "Test app", .allow_input = true}) == EMP_OK,
              "the server allows input");
    const emp_button_desc_t quit = {.text = "Quit", .on_click = stop_from_button};
    emp_check(emp_button_create(emp_test_screen(), &quit) != NULL, "the app has a button that stops the server");
    call(client, "{\"tool\":\"get_widget_tree\",\"arguments\":{\"role\":\"button\"}}\n");
    static const char start[] = "{\"result\":\""; /* The number of the only button is next. */
    const char *line = strstr(client->answer, start);
    const unsigned long number = line != NULL ? strtoul(line + strlen(start), NULL, 10) : 0UL;
    char message[96];
    (void)snprintf(message, sizeof(message), "{\"tool\":\"click\",\"arguments\":{\"widget\":%lu}}\n", number);
    *client = (client_t){.message = message};
    stop_function = stop;
    stop_result = EMP_ERROR_SYSTEM;
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, run_client, client);
    wait_until_sent(client);
    emp_check(emp_test_run(10) == EMP_OK && stop_result == EMP_OK, "the click stops the server");
    emp_test_thread_join(&thread);
    emp_check(client->result != EMP_SOCKET_TIME_UP, "the client does not wait");
}

static void ignore_assertion(const char *message)
{
    (void)message;
}

static void call_on_thread(void *data)
{
    bool *is_refused = data;
    *is_refused = emp_mcp_start("Other") == EMP_ERROR_WRONG_THREAD &&
                  emp_mcp_start_with(&(emp_mcp_desc_t){.name = "Other"}) == EMP_ERROR_WRONG_THREAD &&
                  emp_mcp_stop() == EMP_ERROR_WRONG_THREAD;
}

static void check_wrong_thread(void)
{
    bool is_refused = false;
    emp_test_thread_t thread;
    emp_assert_set(ignore_assertion); /* In a debug build, the wrong thread is also an assertion. */
    emp_test_thread_start(&thread, call_on_thread, &is_refused);
    emp_test_thread_join(&thread);
    emp_assert_set(NULL);
    emp_check(is_refused, "only the UI thread can start and stop the server");
}

static emp_result_t start_result;

static void start_server(void *data)
{
    (void)data;
    start_result = emp_mcp_start("Late");
}

static void check_start(void)
{
    char name[65];
    (void)memset(name, 'x', sizeof(name) - 1U);
    name[sizeof(name) - 1U] = '\0';
    emp_check(emp_mcp_start(NULL) == EMP_ERROR_INVALID_ARGUMENT && emp_mcp_start("") == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_mcp_start(name) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_mcp_start("Caf\xE9") == EMP_ERROR_INVALID_ARGUMENT,
              "a wrong name is an error");
    emp_check(emp_mcp_stop() == EMP_OK, "a stop without a server has no effect");
    emp_check(emp_mcp_start("Test \"app\"") == EMP_OK, "the server starts");
    emp_check(emp_mcp_start("Other") == EMP_ERROR_ALREADY_STARTED, "a second start is an error");
}

int main(void)
{
    static client_t client;
    (void)emp_test_empty_socket_folder();
    emp_check(emp_mcp_start("Early") == EMP_ERROR_NOT_STARTED, "the server needs emp_start");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_start();
    check_wrong_thread();
    check_calls(&client);
    check_blocked_ui_thread(&client);
    check_stop_during_call(&client, emp_mcp_stop, NULL);
    emp_check(emp_mcp_start("Test \"app\"") == EMP_OK, "the server starts again");
    call(&client, "{\"tool\":\"get_theme\",\"arguments\":{}}\n");
    emp_check(has(&client, "{\"result\""), "the new server answers");
    check_late_answer(&client);
    check_late_start(&client);
    check_blocked_wait(&client);
    check_stop_during_wait(&client, emp_mcp_stop);
    emp_check(emp_test_run(100) == EMP_OK && emp_mcp_start("Test \"app\"") == EMP_OK, "the server starts after a wait");
    check_stop_during_call(&client, emp_test_stop, "{\"result\"");

    emp_check(emp_test_start(NULL) == EMP_OK && emp_mcp_start("Test app") == EMP_OK, "the test app starts for a wait");
    check_stop_during_wait(&client, emp_test_stop);

    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts again");
    emp_check(emp_mcp_start("Test app") == EMP_OK && emp_mcp_stop() == EMP_OK, "the server starts and stops without a call");
    emp_check(emp_post(start_server, NULL) == EMP_OK, "a message waits for emp_stop");
    emp_check(emp_test_stop() == EMP_OK && start_result == EMP_ERROR_NOT_STARTED, "the server does not start in emp_stop");

    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts for the clicks");
    check_stop_by_click(&client, emp_mcp_stop);
    lv_obj_clean(emp_test_screen());
    check_stop_by_click(&client, emp_stop);
    emp_check(emp_test_stop() == EMP_ERROR_NOT_STARTED, "the click stopped the app");
    uint32_t processes[EMP_LOCAL_SERVERS_MAX];
    emp_check(emp_local_servers(processes) == 0U, "no socket is left");
    return emp_check_exit_code();
}
