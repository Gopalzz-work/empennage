/* Connections between two programs of the same user on this computer. Only the MCP server and its program use them.
 *
 * A server has a Unix domain socket in a folder of the user. The name of the file is the number of the process. A different
 * user cannot open the folder. Each message is one line of text.
 *
 * The functions write nothing to the log, because each thread can call them. */

#ifndef EMP_INTERNAL_LOCAL_SOCKET_H
#define EMP_INTERNAL_LOCAL_SOCKET_H

#include <empennage/core.h>
#include <stddef.h>
#include <stdint.h>

enum {
    EMP_LOCAL_PATH_SIZE = 108, /* the size of sun_path, with the terminator */
    EMP_LOCAL_SERVERS_MAX = 16
};

typedef enum emp_socket_result {
    EMP_SOCKET_OK = 0,
    EMP_SOCKET_CLOSED,    /* The other program closed the connection, or it does not run. */
    EMP_SOCKET_TIME_UP,   /* The other program did not answer in time. */
    EMP_SOCKET_CANCELLED, /* A thread called emp_local_server_cancel. */
    EMP_SOCKET_TOO_LONG,  /* The line is longer than the limit. */
    EMP_SOCKET_FAILED     /* The system returned an error, or there is no memory. */
} emp_socket_result_t;

typedef struct emp_local_socket {
    intptr_t handle;
} emp_local_socket_t;

typedef struct emp_local_server {
    emp_local_socket_t listener;
    emp_local_socket_t cancel;    /* A byte in this socket ends each wait on the other end. */
    emp_local_socket_t cancelled; /* the other end */
    char path[EMP_LOCAL_PATH_SIZE];
} emp_local_server_t;

/* How long a function can wait */
typedef struct emp_socket_wait {
    uint32_t milliseconds;
    const emp_local_server_t *server; /* The function also ends if this server is cancelled. It can be NULL. */
} emp_socket_wait_t;

/* Returns the number of this process. */
uint32_t emp_process_number(void);

/* Opens the server of this process. A process can have one server. Returns EMP_ERROR_LIMIT_REACHED if the path of the folder
 * is too long, and EMP_ERROR_SYSTEM after an error of the system. */
emp_result_t emp_local_server_open(emp_local_server_t *server);

/* Ends all waits of the server, now and later. Each thread can call it. */
void emp_local_server_cancel(const emp_local_server_t *server);

/* No thread uses the server any more. */
void emp_local_server_close(emp_local_server_t *server);

/* Waits for a client without a time limit. The caller closes the socket. */
emp_socket_result_t emp_local_server_accept(const emp_local_server_t *server, emp_local_socket_t *socket);

/* Writes the process numbers of the servers and returns their count. A server can also be the file of a crashed process:
 * emp_local_socket_connect then removes it. */
size_t emp_local_servers(uint32_t processes[EMP_LOCAL_SERVERS_MAX]);

/* Waits up to one second for a process that opens its server now. Returns EMP_SOCKET_CLOSED if the process has no server, and
 * EMP_SOCKET_TIME_UP if too many clients wait for the server. */
emp_socket_result_t emp_local_socket_connect(uint32_t process, emp_local_socket_t *socket);
void emp_local_socket_close(emp_local_socket_t *socket);

emp_socket_result_t emp_local_socket_send(const emp_local_socket_t *socket, const char *text, size_t length,
                                          emp_socket_wait_t wait);

/* Receives one line. The other program sends nothing after it until it gets an answer. The text has a terminator in place of
 * the line end. The caller releases it with emp_free. limit is the largest length. */
emp_socket_result_t emp_local_socket_receive(const emp_local_socket_t *socket, size_t limit, emp_socket_wait_t wait,
                                             char **text, size_t *length);

#endif
