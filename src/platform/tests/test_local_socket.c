/* Two threads exchange lines through a socket, and a thread ends the wait of a different thread. */

#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include "socket_folder.h"
#include "test_thread.h"

#include <emp_internal/local_socket.h>
#include <emp_internal/memory.h>
#include <emp_internal/thread.h>
#include <empennage/testkit.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_thread.h>

#include <stdio.h>
#include <string.h>

#if !defined(_WIN32)
#include <sys/stat.h>
#endif

enum {
    LONG_LINE = 3 * 1024 * 1024, /* bytes. It is longer than the buffer of a socket. */
    NO_PROCESS = 999999999,      /* No system gives this number to a process. */
    WAIT = 10000,                /* milliseconds */
    SHORT_WAIT = 50
};

static emp_local_server_t server;

/* On Windows, each sleep can take 16 ms. Without the clock, the wait is then almost as long as the time that a client waits
 * for a server. */
static void wait_shortly(void)
{
    const uint64_t start = emp_time_now();
    for (int i = 0; i < SHORT_WAIT && emp_time_now() - start < SHORT_WAIT; i++) {
        emp_test_thread_sleep();
    }
}

typedef struct pair {
    emp_local_socket_t client;
    emp_local_socket_t app;
} pair_t;

static pair_t connect_pair(void)
{
    pair_t pair;
    emp_check(emp_local_socket_connect(emp_process_number(), &pair.client) == EMP_SOCKET_OK, "a client connects");
    emp_check(emp_local_server_accept(&server, &pair.app) == EMP_SOCKET_OK, "the server accepts the client");
    return pair;
}

static void close_pair(pair_t *pair)
{
    emp_local_socket_close(&pair->client);
    emp_local_socket_close(&pair->app);
}

static emp_socket_result_t receive(const emp_local_socket_t *socket, size_t limit, uint32_t milliseconds, const char *expected)
{
    char *text = NULL;
    size_t length = 0;
    const emp_socket_result_t result =
        emp_local_socket_receive(socket, limit, (emp_socket_wait_t){.milliseconds = milliseconds}, &text, &length);
    emp_check(result == EMP_SOCKET_OK ? strcmp(text, expected) == 0 && length == strlen(expected) : text == NULL,
              "the line is correct, or there is none");
    emp_free(text);
    return result;
}

static bool send_text(const emp_local_socket_t *socket, const char *text)
{
    return emp_local_socket_send(socket, text, strlen(text), (emp_socket_wait_t){.milliseconds = WAIT}) == EMP_SOCKET_OK;
}

/* Only the main thread can call emp_check. */
typedef struct sender {
    const emp_local_socket_t *socket;
    bool is_sent;
} sender_t;

static void send_pieces(void *data)
{
    sender_t *sender = data;
    const bool is_first_sent = send_text(sender->socket, "hel");
    wait_shortly();
    sender->is_sent = send_text(sender->socket, "lo\n") && is_first_sent;
}

static void check_lines(void)
{
    pair_t pair = connect_pair();
    emp_test_thread_t thread;
    sender_t sender = {.socket = &pair.client};
    emp_test_thread_start(&thread, send_pieces, &sender);
    const emp_socket_result_t received = receive(&pair.app, 5, WAIT, "hello");
    emp_test_thread_join(&thread);
    emp_check(sender.is_sent && received == EMP_SOCKET_OK, "a line in two pieces arrives, also at the limit");
    emp_check(send_text(&pair.app, "\n") && receive(&pair.client, 5, WAIT, "") == EMP_SOCKET_OK, "an empty line arrives");
    emp_check(receive(&pair.client, 5, SHORT_WAIT, "") == EMP_SOCKET_TIME_UP, "a wait has a time limit");
    emp_check(send_text(&pair.client, "too long\n") && receive(&pair.app, 5, WAIT, "") == EMP_SOCKET_TOO_LONG, "a line above the limit is an error");
    close_pair(&pair);

    pair = connect_pair();
    emp_check(send_text(&pair.client, "half"), "a part of a line is sent");
    emp_local_socket_close(&pair.client);
    emp_check(receive(&pair.app, 5, WAIT, "") == EMP_SOCKET_CLOSED, "a closed connection is an error");
    close_pair(&pair);
}

static void send_long_line(void *data)
{
    sender_t *sender = data;
    char *line = emp_alloc(LONG_LINE + 1);
    if (line == NULL) {
        return;
    }
    (void)memset(line, 'x', LONG_LINE);
    line[LONG_LINE] = '\n';
    sender->is_sent = emp_local_socket_send(sender->socket, line, LONG_LINE + 1,
                                            (emp_socket_wait_t){.milliseconds = WAIT}) == EMP_SOCKET_OK;
    emp_free(line);
}

static void check_long_line(void)
{
    pair_t pair = connect_pair();
    emp_test_thread_t thread;
    char *text = NULL;
    size_t length = 0;
    sender_t sender = {.socket = &pair.app};
    emp_test_thread_start(&thread, send_long_line, &sender);
    const emp_socket_result_t received =
        emp_local_socket_receive(&pair.client, LONG_LINE, (emp_socket_wait_t){.milliseconds = WAIT}, &text, &length);
    emp_test_thread_join(&thread);
    emp_check(sender.is_sent && received == EMP_SOCKET_OK && length == LONG_LINE && text != NULL && text[0] == 'x' && text[LONG_LINE - 1] == 'x',
              "a long line arrives");
    emp_free(text);
    close_pair(&pair);
}

/* --- Cancel --- */

static void wait_for_client(void *data)
{
    emp_socket_result_t *result = data;
    emp_local_socket_t socket;
    *result = emp_local_server_accept(&server, &socket);
    emp_local_socket_close(&socket);
}

static void check_cancel(void)
{
    pair_t pair = connect_pair();
    emp_socket_result_t result = EMP_SOCKET_OK;
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, wait_for_client, &result);
    wait_shortly();
    emp_local_server_cancel(&server);
    emp_test_thread_join(&thread);
    emp_check(result == EMP_SOCKET_CANCELLED, "a cancel ends the wait for a client");
    char *text = NULL;
    size_t length = 0;
    const emp_socket_wait_t wait = {.milliseconds = WAIT, .server = &server};
    emp_check(emp_local_socket_receive(&pair.app, 5, wait, &text, &length) == EMP_SOCKET_CANCELLED,
              "a cancel ends also a later wait for a line");
    close_pair(&pair);
}

/* --- Start --- */

typedef struct early_client {
    emp_local_socket_t socket;
    emp_socket_result_t result;
} early_client_t;

static void connect_early(void *data)
{
    early_client_t *client = data;
    client->result = emp_local_socket_connect(emp_process_number(), &client->socket);
    SDL_CleanupTLS(); /* SDL3 does this only for its own threads. */
}

/* A client can see the file of a server that does not listen yet. */
static void check_early_client(void)
{
    early_client_t client;
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, connect_early, &client);
    wait_shortly();
    emp_check(emp_local_server_open(&server) == EMP_OK, "the server opens");
    emp_test_thread_join(&thread);
    emp_check(client.result == EMP_SOCKET_OK, "a client waits for a server that starts now");
    emp_local_socket_close(&client.socket);
    emp_local_server_close(&server);
}

/* --- Files --- */

static void check_old_file(const char *folder)
{
    char path[256];
    (void)snprintf(path, sizeof(path), "%s/%d.socket", folder, (int)NO_PROCESS);
    emp_check(SDL_SaveFile(path, "", 0), "a crashed process left its file");
    uint32_t processes[EMP_LOCAL_SERVERS_MAX];
    emp_check(emp_local_servers(processes) == 2U, "the list has the server and the old file");
    emp_local_socket_t socket;
    emp_check(emp_local_socket_connect(NO_PROCESS, &socket) == EMP_SOCKET_CLOSED && !SDL_GetPathInfo(path, NULL),
              "a connection to the crashed process fails and removes the file");
    emp_check(emp_local_servers(processes) == 1U && processes[0] == emp_process_number(), "the list has only the server");
}

static void check_folder(const char *folder)
{
    char path[EMP_LOCAL_PATH_SIZE + 1];
    (void)memset(path, 'x', sizeof(path) - 1U);
    path[sizeof(path) - 1U] = '\0';
    SDL_Environment *environment = SDL_GetEnvironment();
    emp_check(SDL_SetEnvironmentVariable(environment, "EMP_MCP_FOLDER", path, true), "the folder changes");
    emp_check(emp_local_server_open(&server) == EMP_ERROR_LIMIT_REACHED, "a path that is too long is an error");
#if !defined(_WIN32)
    char open_folder[EMP_LOCAL_PATH_SIZE + 8];
    char file[sizeof(open_folder) + 16];
    (void)snprintf(open_folder, sizeof(open_folder), "%s/open", folder);
    emp_check(mkdir(open_folder, S_IRWXU) == 0 && chmod(open_folder, S_IRWXU | S_IRGRP | S_IXGRP) == 0,
              "other users can open the folder");
    emp_check(SDL_SetEnvironmentVariable(environment, "EMP_MCP_FOLDER", open_folder, true), "the folder changes");
    emp_check(emp_local_server_open(&server) == EMP_ERROR_SYSTEM, "the server does not use a folder that is open to others");
    uint32_t processes[EMP_LOCAL_SERVERS_MAX];
    emp_local_socket_t socket;
    (void)snprintf(file, sizeof(file), "%s/1.socket", open_folder);
    emp_check(SDL_SaveFile(file, "", 0) && emp_local_servers(processes) == 0U &&
                  emp_local_socket_connect(1, &socket) == EMP_SOCKET_CLOSED && SDL_GetPathInfo(file, NULL),
              "a client does not use this folder");
    emp_check(SDL_RemovePath(file) && SDL_RemovePath(open_folder), "the test removes the folder");
#endif
    emp_check(SDL_SetEnvironmentVariable(environment, "EMP_MCP_FOLDER", folder, true), "the folder is the old one");
}

int main(void)
{
    /* SDL3 prepares its clock at the first call, and two threads must not do this at the same time. In an app, the start of
     * SDL3 does it. */
    (void)emp_time_now();
    char folder[EMP_LOCAL_PATH_SIZE] = "";
    const size_t folder_length = SDL_strlcpy(folder, emp_test_empty_socket_folder(), sizeof(folder));
    emp_check(folder_length > 0U && folder_length < sizeof(folder), "the test has a folder with a short path");
    check_early_client();
    emp_check(emp_local_server_open(&server) == EMP_OK, "the server opens again");
    check_lines();
    check_long_line();
    check_old_file(folder);
    check_cancel();
    emp_local_server_close(&server);
    uint32_t processes[EMP_LOCAL_SERVERS_MAX];
    emp_check(emp_local_servers(processes) == 0U, "a closed server leaves no file");
    emp_local_socket_t socket;
    emp_check(emp_local_socket_connect(emp_process_number(), &socket) == EMP_SOCKET_CLOSED,
              "a client does not find a process without a server");
    emp_check(emp_local_server_open(&server) == EMP_OK, "the server opens again");
    pair_t pair = connect_pair();
    close_pair(&pair);
    emp_local_server_close(&server);
    check_folder(folder);
    return emp_check_exit_code();
}
