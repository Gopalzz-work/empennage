/* The connection of the app. A thread waits for the program empennage_mcp and gives each call to the UI thread.
 *
 * - The thread uses no widget and writes nothing to the log. It only reads and writes messages.
 * - The UI thread never waits for the thread, except in emp_mcp_stop and emp_stop. Both first cancel all waits of the thread.
 * - If the UI thread does not answer in time, the thread leaves its call. The UI thread then releases the call and does not
 *   start the tool, because the agent already got an error.
 * - A tool that waits returns without an answer. A timer then runs it again. The thread waits for the answer, thus the server
 *   starts no other call until then. */

#include "mcp_private.h"
#include "message_private.h"

#include <emp_internal/core.h>
#include <emp_internal/local_socket.h>
#include <emp_internal/memory.h>
#include <emp_internal/platform.h>
#include <emp_internal/thread.h>
#include <empennage/mcp.h>
#include <empennage/post.h>
#include <empennage/version.h>
#include <lvgl.h>

#include <stdio.h>
#include <string.h>

enum {
    CLIENT_TIME = 2000, /* milliseconds. The program sends and receives at once. */
    LOOK_TIME = 20      /* milliseconds between two looks of a tool that waits */
};

typedef struct request {
    char tool[EMP_MCP_TOOL_NAME_SIZE];
    emp_mcp_item_t arguments;
    char *text; /* the message that contains the arguments */
    uint64_t wait_end; /* A tool must not wait after this time. The time before the first run on the UI thread counts also. */
    emp_mcp_answer_t answer;
    bool is_done; /* The monitor protects this value and the next one. */
    bool is_left; /* The thread does not wait any more. The UI thread releases the request. */
} request_t;

typedef struct server {
    char name[EMP_MCP_APP_NAME_SIZE];
    emp_local_server_t sockets;
    emp_thread_t *thread;   /* NULL: the server does not run. */
    emp_monitor_t *monitor; /* It exists until emp_stop, because a request that the thread left can use it. */
    bool stops;             /* The monitor protects this value. */
    lv_timer_t *timer;      /* It has the request of a tool that waits. NULL: no tool waits. Only the UI thread uses it. */
    bool allows_input;      /* Only the UI thread uses it. */
} server_t;

static server_t server;

/* --- The UI thread runs a call --- */

static void release_request(request_t *request)
{
    emp_mcp_answer_release(&request->answer);
    emp_free(request->text);
    emp_free(request);
}

/* The thread left the request of a tool that waits. */
static void release_waiting_request(void)
{
    if (server.timer != NULL) {
        release_request(lv_timer_get_user_data(server.timer));
        lv_timer_delete(server.timer);
        server.timer = NULL;
    }
}

static void run_again(lv_timer_t *timer);

/* Returns false if there is no memory. */
static bool run_later(request_t *request)
{
    release_waiting_request(); /* The thread has only one call, thus it left an older one. */
    server.timer = lv_timer_create(run_again, LOOK_TIME, request);
    if (server.timer == NULL) {
        return false;
    }
    lv_timer_set_repeat_count(server.timer, 1); /* LVGL deletes the timer after its function. */
    return true;
}

static bool is_request_left(const request_t *request)
{
    emp_monitor_lock(server.monitor);
    const bool is_left = request->is_left;
    emp_monitor_unlock(server.monitor);
    return is_left;
}

static void run_request(void *data)
{
    request_t *request = data;
    if (!is_request_left(request)) {
        request->answer.must_end = emp_time_now() >= request->wait_end;
        emp_mcp_run(request->tool, request->arguments.text, request->arguments.length, &request->answer);
    }
    if (request->answer.is_waiting && !is_request_left(request)) {
        if (run_later(request)) {
            return;
        }
        (void)snprintf(request->answer.error, sizeof(request->answer.error), "The app has no memory for the wait.");
    }
    emp_monitor_lock(server.monitor);
    const bool is_left = request->is_left;
    request->is_done = true;
    emp_monitor_signal(server.monitor);
    emp_monitor_unlock(server.monitor);
    if (is_left) { /* Otherwise the thread owns the request now. */
        release_request(request);
    }
}

static void run_again(lv_timer_t *timer)
{
    server.timer = NULL;
    run_request(lv_timer_get_user_data(timer));
}

/* --- The thread --- */

/* Returns false if the UI thread did not complete the call. The request then belongs to the UI thread. */
static bool wait_for_ui_thread(request_t *request)
{
    const uint64_t end = emp_time_now() + EMP_MCP_ANSWER_TIME;
    emp_monitor_lock(server.monitor);
    uint64_t now = emp_time_now();
    while (!request->is_done && !server.stops && now < end) { /* The time limits the loop. */
        emp_monitor_wait(server.monitor, (uint32_t)(end - now));
        now = emp_time_now();
    }
    const bool is_done = request->is_done;
    request->is_left = !is_done;
    emp_monitor_unlock(server.monitor);
    return is_done;
}

static void write_error(emp_json_writer_t *json, const char *error)
{
    emp_json_write_object(json);
    emp_json_write_key(json, "error");
    emp_json_write_text(json, error);
    emp_json_write_object_end(json);
}

static void write_answer(emp_json_writer_t *json, const emp_mcp_answer_t *answer)
{
    if (answer->error[0] != '\0') {
        write_error(json, answer->error);
        return;
    }
    emp_json_write_object(json);
    emp_json_write_key(json, "result");
    if (answer->json.text != NULL) {
        emp_json_write_value(json, answer->json.text, answer->json.length);
    } else {
        emp_json_write_null(json);
    }
    if (answer->png != NULL) {
        emp_json_write_key(json, "png");
        emp_json_write_base64(json, answer->png, answer->png_size);
    }
    emp_json_write_object_end(json);
}

/* Runs the call of a message and writes the answer. The function takes text. */
static void answer_message(char *text, size_t length, emp_json_writer_t *json)
{
    request_t *request = emp_alloc_zeroed(1, sizeof(*request));
    if (request == NULL) {
        emp_free(text);
        write_error(json, "The app has no memory for the call.");
        return;
    }
    request->text = text;
    request->wait_end = emp_time_now() + EMP_MCP_WAIT_TIME_MAX;
    if (!emp_mcp_is_object(text, length) ||
        !emp_mcp_find_text(text, length, "tool", request->tool, sizeof(request->tool)) ||
        !emp_mcp_find_item(text, length, "arguments", &request->arguments)) {
        write_error(json, "The app does not understand the message.");
        release_request(request);
        return;
    }
    const emp_result_t posted = emp_post(run_request, request);
    if (posted != EMP_OK) {
        write_error(json, posted == EMP_ERROR_NOT_STARTED ? "The app stops now." : "The app does not answer.");
        release_request(request);
        return;
    }
    if (!wait_for_ui_thread(request)) {
        write_error(json, "The app does not answer. Its UI thread is busy, or a debugger stopped it.");
        return;
    }
    write_answer(json, &request->answer);
    release_request(request);
}

/* Sends one line. */
static bool send_json(const emp_local_socket_t *socket, emp_json_writer_t *json)
{
    if (emp_json_writer_result(json) != EMP_OK) {
        return false;
    }
    json->text[json->length] = '\n'; /* This byte replaces the terminator. */
    const emp_socket_wait_t wait = {.milliseconds = CLIENT_TIME, .server = &server.sockets};
    return emp_local_socket_send(socket, json->text, json->length + 1U, wait) == EMP_SOCKET_OK;
}

static bool send_app(const emp_local_socket_t *socket)
{
    emp_json_writer_t json = emp_json_writer_open(EMP_MCP_REQUEST_MAX);
    emp_json_write_object(&json);
    emp_json_write_key(&json, "app");
    emp_json_write_text(&json, server.name);
    emp_json_write_key(&json, "version");
    emp_json_write_number(&json, EMP_VERSION);
    emp_json_write_object_end(&json);
    const bool is_sent = send_json(socket, &json);
    emp_free(json.text);
    return is_sent;
}

/* A client that only looks for the name of the app closes the connection after the first message. */
static void serve_client(const emp_local_socket_t *socket)
{
    char *text = NULL;
    size_t length = 0;
    const emp_socket_wait_t wait = {.milliseconds = CLIENT_TIME, .server = &server.sockets};
    if (!send_app(socket) || emp_local_socket_receive(socket, EMP_MCP_REQUEST_MAX, wait, &text, &length) != EMP_SOCKET_OK) {
        return;
    }
    emp_json_writer_t json = emp_json_writer_open(EMP_MCP_ANSWER_MAX);
    answer_message(text, length, &json);
    if (emp_json_writer_result(&json) != EMP_OK) {
        emp_free(json.text);
        json = emp_json_writer_open(EMP_MCP_ANSWER_MAX);
        write_error(&json, "The app has no memory for the answer.");
    }
    (void)send_json(socket, &json); /* After a failure, the program tells the agent that the app did not answer. */
    emp_free(json.text);
}

/* The loop has no limit (docs/code-rules.md). emp_local_server_cancel ends it. */
static void serve(void *data)
{
    (void)data;
    emp_local_socket_t socket;
    emp_socket_result_t result = emp_local_server_accept(&server.sockets, &socket);
    while (result != EMP_SOCKET_CANCELLED) {
        if (result == EMP_SOCKET_OK) {
            serve_client(&socket);
            emp_local_socket_close(&socket);
        }
        result = emp_local_server_accept(&server.sockets, &socket);
    }
}

/* --- Start and stop --- */

static void stop_server(void)
{
    server.allows_input = false;
    if (server.thread == NULL) {
        return;
    }
    emp_monitor_lock(server.monitor);
    server.stops = true;
    emp_monitor_signal(server.monitor);
    emp_monitor_unlock(server.monitor);
    emp_local_server_cancel(&server.sockets);
    emp_thread_join(server.thread);
    server.thread = NULL;
    emp_local_server_close(&server.sockets);
    release_waiting_request();
    emp_mcp_log_stop();
}

/* emp_stop handled all messages, thus no request exists any more. */
static void stop_with_app(void)
{
    stop_server();
    emp_monitor_destroy(server.monitor);
    server.monitor = NULL;
}

/* The program reads the name with a buffer of the same size. A byte that is not correct UTF-8 would need more space there. */
static bool is_correct_name(const char *name)
{
    const size_t length = name != NULL ? strlen(name) : 0U;
    if (length == 0U || length >= sizeof(server.name)) {
        return false;
    }
    size_t at = 0;
    size_t size = 1;
    while (at < length && size > 0U) {
        size = emp_json_character_size(name + at, length - at);
        at += size;
    }
    return size > 0U;
}

static emp_result_t start_thread(void)
{
    if (server.monitor == NULL) {
        server.monitor = emp_monitor_create();
    }
    if (server.monitor == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    const emp_result_t opened = emp_local_server_open(&server.sockets);
    if (opened != EMP_OK) {
        return opened;
    }
    server.stops = false;
    server.thread = emp_thread_start("empennage_mcp", serve, NULL);
    if (server.thread == NULL) {
        emp_local_server_close(&server.sockets);
        return EMP_ERROR_SYSTEM;
    }
    return EMP_OK;
}

bool emp_mcp_allows_input(void)
{
    return server.allows_input;
}

static void log_start(void)
{
    const unsigned int process = (unsigned int)emp_process_number();
    emp_log(EMP_LOG_INFO, "The MCP server runs. A coding agent of this user can see and change the app \"%s\" (process %u).",
            server.name, process);
    if (server.allows_input) {
        /* The default log shows only warnings and errors. */
        emp_log(EMP_LOG_WARNING,
                "A coding agent of this user can click and type in the app \"%s\" (process %u). A click starts the real action.",
                server.name, process);
    }
}

emp_result_t emp_mcp_start_with(const emp_mcp_desc_t *desc)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    const char *name = desc != NULL ? desc->name : NULL;
    if (!is_correct_name(name)) {
        emp_log(EMP_LOG_ERROR, "The MCP server needs a name with 1 to 63 bytes of UTF-8 text.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (server.thread != NULL) {
        emp_log(EMP_LOG_ERROR, "The MCP server runs already.");
        return EMP_ERROR_ALREADY_STARTED;
    }
    if (!emp_platform_on_stop(stop_with_app)) {
        emp_log(EMP_LOG_ERROR, "The MCP server cannot start while emp_stop runs.");
        return EMP_ERROR_NOT_STARTED;
    }
    (void)memcpy(server.name, name, strlen(name) + 1U);
    const emp_result_t result = emp_mcp_log_start() ? start_thread() : EMP_ERROR_OUT_OF_MEMORY;
    if (result == EMP_OK) {
        server.allows_input = desc->allow_input;
        log_start();
    } else {
        emp_log(EMP_LOG_ERROR, "The MCP server did not start: %s. It needs a folder for its socket with a short path.",
                emp_result_text(result));
        emp_mcp_log_stop();
    }
    return result;
}

emp_result_t emp_mcp_start(const char *name)
{
    return emp_mcp_start_with(&(emp_mcp_desc_t){.name = name});
}

emp_result_t emp_mcp_stop(void)
{
    const emp_result_t check = emp_check_ui_call();
    if (check == EMP_OK) {
        stop_server();
    }
    return check;
}
