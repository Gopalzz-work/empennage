/* Unix domain sockets. Windows 10 and later also has them, with the functions of Windows Sockets. */

#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include <emp_internal/local_socket.h>
#include <emp_internal/memory.h>
#include <emp_internal/thread.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

#include <limits.h>
#include <stdbool.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>

#include <afunix.h>
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#endif

#define SOCKET_FILE_END ".socket"
#define FOLDER_VARIABLE "EMP_MCP_FOLDER" /* The tests use their own folders. */

enum {
    NO_SOCKET = -1,
    CLIENTS_MAX = 8,          /* These clients can wait for emp_local_server_accept. */
    PAUSE_AFTER_ERROR = 100,  /* milliseconds */
    CONNECT_TIME = 1000,
    CONNECT_PAUSE = 10,
    FIRST_CAPACITY = 4096
};

/* --- The functions of the system --- */

#if defined(_WIN32)

typedef SOCKET handle_t;
typedef WSAPOLLFD poll_item_t;

/* Windows counts the calls of WSAStartup. Each socket has one call. */
static bool start_sockets(void)
{
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

static void close_handle(handle_t handle)
{
    (void)closesocket(handle);
    (void)WSACleanup();
}

/* Returns NO_SOCKET after an error. The programs that the app starts do not get the socket. */
static intptr_t open_handle(void)
{
    if (!start_sockets()) {
        return NO_SOCKET;
    }
    const SOCKET handle =
        WSASocketW(AF_UNIX, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED | WSA_FLAG_NO_HANDLE_INHERIT);
    if (handle == INVALID_SOCKET) {
        (void)WSACleanup();
        return NO_SOCKET;
    }
    return (intptr_t)handle;
}

static intptr_t accept_handle(handle_t listener)
{
    if (!start_sockets()) {
        return NO_SOCKET;
    }
    const SOCKET handle = accept(listener, NULL, NULL);
    if (handle == INVALID_SOCKET) {
        (void)WSACleanup();
        return NO_SOCKET;
    }
    (void)SetHandleInformation((HANDLE)handle, HANDLE_FLAG_INHERIT, 0); /* A failure has no effect on the connection. */
    return (intptr_t)handle;
}

static bool set_no_wait(handle_t handle)
{
    u_long no_wait = 1;
    return ioctlsocket(handle, (long)FIONBIO, &no_wait) == 0;
}

/* The connection does not wait for emp_local_server_accept. */
static bool connect_handle(handle_t handle, const struct sockaddr_un *address)
{
    return connect(handle, (const struct sockaddr *)address, (int)sizeof(*address)) == 0 && set_no_wait(handle);
}

static int poll_items(poll_item_t *items, unsigned int count, int milliseconds)
{
    return WSAPoll(items, count, milliseconds);
}

static bool must_try_again(void)
{
    const int error = WSAGetLastError();
    return error == WSAEWOULDBLOCK || error == WSAEINTR;
}

static int send_bytes(handle_t handle, const char *data, size_t size)
{
    return send(handle, data, size > INT_MAX ? INT_MAX : (int)size, 0);
}

static int receive_bytes(handle_t handle, char *data, size_t size)
{
    return recv(handle, data, size > INT_MAX ? INT_MAX : (int)size, 0);
}

uint32_t emp_process_number(void)
{
    return GetCurrentProcessId();
}

static bool process_runs(uint32_t process)
{
    HANDLE handle = OpenProcess(SYNCHRONIZE, FALSE, process);
    if (handle == NULL) {
        return GetLastError() == ERROR_ACCESS_DENIED;
    }
    const bool runs = WaitForSingleObject(handle, 0) == WAIT_TIMEOUT;
    (void)CloseHandle(handle);
    return runs;
}

/* Only the user, the administrators and the system can open the local application data. */
static bool write_folder(char folder[EMP_LOCAL_PATH_SIZE])
{
    const char *root = SDL_getenv("LOCALAPPDATA");
    if (root == NULL) {
        return false;
    }
    const int length = SDL_snprintf(folder, EMP_LOCAL_PATH_SIZE, "%s\\empennage-mcp", root);
    return length > 0 && length < EMP_LOCAL_PATH_SIZE;
}

/* A different user cannot change the local application data. */
static bool is_safe_folder(const char *folder)
{
    (void)folder;
    return true;
}

static bool make_folder(const char *folder)
{
    return SDL_CreateDirectory(folder);
}

#else

typedef int handle_t;
typedef struct pollfd poll_item_t;

static bool set_no_wait(handle_t handle)
{
    /* The programs that the app starts do not get the socket. */
    return fcntl(handle, F_SETFL, O_NONBLOCK) == 0 && fcntl(handle, F_SETFD, FD_CLOEXEC) == 0;
}

static void close_handle(handle_t handle)
{
    (void)close(handle);
}

static intptr_t open_handle(void)
{
    const int handle = socket(AF_UNIX, SOCK_STREAM, 0);
    if (handle >= 0 && !set_no_wait(handle)) {
        close_handle(handle);
        return NO_SOCKET;
    }
    return handle;
}

static intptr_t accept_handle(handle_t listener)
{
    return accept(listener, NULL, NULL);
}

/* The connection does not wait for emp_local_server_accept. If too many clients wait, the result is EAGAIN. */
static bool connect_handle(handle_t handle, const struct sockaddr_un *address)
{
    return connect(handle, (const struct sockaddr *)address, (socklen_t)sizeof(*address)) == 0;
}

static int poll_items(poll_item_t *items, unsigned int count, int milliseconds)
{
    return poll(items, (nfds_t)count, milliseconds);
}

static bool must_try_again(void)
{
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
}

static int send_bytes(handle_t handle, const char *data, size_t size)
{
    return (int)send(handle, data, size > INT_MAX ? INT_MAX : size, MSG_NOSIGNAL);
}

static int receive_bytes(handle_t handle, char *data, size_t size)
{
    return (int)recv(handle, data, size > INT_MAX ? INT_MAX : size, 0);
}

uint32_t emp_process_number(void)
{
    return (uint32_t)getpid();
}

static bool process_runs(uint32_t process)
{
    return process > 0U && process <= INT_MAX && (kill((pid_t)process, 0) == 0 || errno == EPERM);
}

/* An MCP client does not give all environment variables to its servers, thus the path uses none of them. */
static bool write_folder(char folder[EMP_LOCAL_PATH_SIZE])
{
    const int length = SDL_snprintf(folder, EMP_LOCAL_PATH_SIZE, "/tmp/empennage-mcp-%lu", (unsigned long)getuid());
    return length > 0 && length < EMP_LOCAL_PATH_SIZE;
}

/* All users can write to /tmp, thus the folder can belong to a different user. This user could then act as an app. */
static bool is_safe_folder(const char *folder)
{
    struct stat info;
    return lstat(folder, &info) == 0 && S_ISDIR(info.st_mode) && info.st_uid == getuid() &&
           (info.st_mode & (S_IRWXG | S_IRWXO)) == 0U;
}

static bool make_folder(const char *folder)
{
    return (mkdir(folder, S_IRWXU) == 0 || errno == EEXIST) && is_safe_folder(folder);
}

#endif

/* --- Paths --- */

/* Returns false if the path is too long or not known. */
static bool find_folder(char folder[EMP_LOCAL_PATH_SIZE])
{
    const char *variable = SDL_getenv(FOLDER_VARIABLE);
    if (variable == NULL || variable[0] == '\0') {
        return write_folder(folder);
    }
    return SDL_strlcpy(folder, variable, EMP_LOCAL_PATH_SIZE) < EMP_LOCAL_PATH_SIZE;
}

static bool write_path(char path[EMP_LOCAL_PATH_SIZE], const char *folder, uint32_t process, const char *end)
{
    const int length = SDL_snprintf(path, EMP_LOCAL_PATH_SIZE, "%s/%u%s", folder, (unsigned int)process, end);
    return length > 0 && length < EMP_LOCAL_PATH_SIZE;
}

static struct sockaddr_un address_of(const char path[EMP_LOCAL_PATH_SIZE])
{
    struct sockaddr_un address = {.sun_family = AF_UNIX};
    _Static_assert(sizeof(address.sun_path) == EMP_LOCAL_PATH_SIZE, "Each path has space in an address.");
    (void)memcpy(address.sun_path, path, EMP_LOCAL_PATH_SIZE);
    return address;
}

/* --- Sockets --- */

static bool is_open(const emp_local_socket_t *socket)
{
    return socket->handle != NO_SOCKET;
}

void emp_local_socket_close(emp_local_socket_t *socket)
{
    if (is_open(socket)) {
        close_handle((handle_t)socket->handle);
    }
    socket->handle = NO_SOCKET;
}

/* Waits until the socket is ready. EMP_SOCKET_OK can also be too early, thus the caller then tries again. end is a time of
 * emp_time_now, and UINT64_MAX is no limit. */
static emp_socket_result_t wait_until_ready(const emp_local_socket_t *socket, short events,
                                            const emp_local_server_t *server, uint64_t end)
{
    const uint64_t now = emp_time_now();
    if (now >= end) {
        return EMP_SOCKET_TIME_UP;
    }
    int milliseconds = -1;
    if (end != UINT64_MAX) {
        milliseconds = end - now > INT_MAX ? INT_MAX : (int)(end - now);
    }
    poll_item_t items[2] = {{.fd = (handle_t)socket->handle, .events = events}};
    if (server != NULL) {
        items[1] = (poll_item_t){.fd = (handle_t)server->cancelled.handle, .events = POLLIN};
    }
    const int ready = poll_items(items, server != NULL ? 2U : 1U, milliseconds);
    if (ready < 0) {
        return must_try_again() ? EMP_SOCKET_OK : EMP_SOCKET_FAILED;
    }
    if (server != NULL && items[1].revents != 0) {
        return EMP_SOCKET_CANCELLED;
    }
    return ready > 0 ? EMP_SOCKET_OK : EMP_SOCKET_TIME_UP;
}

emp_socket_result_t emp_local_socket_send(const emp_local_socket_t *socket, const char *text, size_t length,
                                          emp_socket_wait_t wait)
{
    const uint64_t end = emp_time_now() + wait.milliseconds;
    emp_socket_result_t result = EMP_SOCKET_OK;
    size_t sent = 0;
    while (sent < length && result == EMP_SOCKET_OK) { /* The time limits the loop. */
        const int count = send_bytes((handle_t)socket->handle, text + sent, length - sent);
        if (count > 0) {
            sent += (size_t)count;
        } else if (count < 0 && must_try_again()) {
            result = wait_until_ready(socket, POLLOUT, wait.server, end);
        } else {
            result = EMP_SOCKET_CLOSED;
        }
    }
    return result;
}

/* Makes space for one more byte and the terminator. */
static bool grow(char **text, size_t length, size_t *capacity, size_t limit)
{
    if (length + 1U < *capacity) {
        return true;
    }
    size_t larger = *capacity == 0U ? FIRST_CAPACITY : *capacity * 2U;
    larger = larger > limit + 2U ? limit + 2U : larger; /* the line end and the terminator */
    char *block = emp_realloc(*text, larger);
    if (block == NULL) {
        return false;
    }
    *text = block;
    *capacity = larger;
    return true;
}

/* Reads until the line end. The result is EMP_SOCKET_OK if text has the full line with its end. */
static emp_socket_result_t receive_all(const emp_local_socket_t *socket, size_t limit, emp_socket_wait_t wait, char **text,
                                       size_t *length)
{
    const uint64_t end = emp_time_now() + wait.milliseconds;
    size_t capacity = 0;
    emp_socket_result_t result = EMP_SOCKET_OK;
    while (result == EMP_SOCKET_OK) { /* The time limits the loop. */
        if (*length > limit) {
            return EMP_SOCKET_TOO_LONG;
        }
        if (!grow(text, *length, &capacity, limit)) {
            return EMP_SOCKET_FAILED;
        }
        const int count = receive_bytes((handle_t)socket->handle, *text + *length, capacity - *length - 1U);
        if (count > 0) {
            *length += (size_t)count;
            if ((*text)[*length - 1U] == '\n') {
                return EMP_SOCKET_OK;
            }
        } else if (count < 0 && must_try_again()) {
            result = wait_until_ready(socket, POLLIN, wait.server, end);
        } else {
            result = EMP_SOCKET_CLOSED;
        }
    }
    return result;
}

emp_socket_result_t emp_local_socket_receive(const emp_local_socket_t *socket, size_t limit, emp_socket_wait_t wait,
                                             char **text, size_t *length)
{
    *text = NULL;
    *length = 0;
    const emp_socket_result_t result = receive_all(socket, limit, wait, text, length);
    if (result != EMP_SOCKET_OK) {
        emp_free(*text);
        *text = NULL;
        *length = 0;
        return result;
    }
    (*length)--;
    (*text)[*length] = '\0';
    return EMP_SOCKET_OK;
}

static emp_socket_result_t connect_to(const char path[EMP_LOCAL_PATH_SIZE], emp_local_socket_t *socket)
{
    socket->handle = open_handle();
    if (!is_open(socket)) {
        return EMP_SOCKET_FAILED;
    }
    const struct sockaddr_un address = address_of(path);
    if (connect_handle((handle_t)socket->handle, &address)) {
        return EMP_SOCKET_OK;
    }
    /* EAGAIN: the server runs, but too many clients wait already. */
    const emp_socket_result_t result = must_try_again() ? EMP_SOCKET_TIME_UP : EMP_SOCKET_CLOSED;
    emp_local_socket_close(socket);
    return result;
}

emp_socket_result_t emp_local_socket_connect(uint32_t process, emp_local_socket_t *socket)
{
    char folder[EMP_LOCAL_PATH_SIZE];
    char path[EMP_LOCAL_PATH_SIZE] = "";
    socket->handle = NO_SOCKET;
    if (!find_folder(folder) || !write_path(path, folder, process, SOCKET_FILE_END)) {
        return EMP_SOCKET_FAILED;
    }
    const uint64_t end = emp_time_now() + CONNECT_TIME;
    /* The first server of the user makes the folder. */
    emp_socket_result_t result = is_safe_folder(folder) ? connect_to(path, socket) : EMP_SOCKET_CLOSED;
    /* The system also refuses a client between bind and listen of a new server. */
    while (result == EMP_SOCKET_CLOSED && process_runs(process) && emp_time_now() < end) { /* The time limits the loop. */
        emp_time_sleep(CONNECT_PAUSE);
        result = is_safe_folder(folder) ? connect_to(path, socket) : EMP_SOCKET_CLOSED;
    }
    /* A crashed process left the file. A different process can have its number now, thus the file goes away also if the process
     * runs. After a failure, the next call tries it again. */
    if (result == EMP_SOCKET_CLOSED && is_safe_folder(folder)) {
        (void)SDL_RemovePath(path);
    }
    return result;
}

/* --- The server --- */

/* A new listener replaces the file of an old process with the same number. */
static emp_local_socket_t listen_at(const char path[EMP_LOCAL_PATH_SIZE])
{
    emp_local_socket_t listener = {.handle = open_handle()};
    if (is_open(&listener)) {
        const handle_t handle = (handle_t)listener.handle;
        const struct sockaddr_un address = address_of(path);
        (void)SDL_RemovePath(path); /* If it fails, bind also fails. */
        if (bind(handle, (const struct sockaddr *)&address, sizeof(address)) != 0 || listen(handle, CLIENTS_MAX) != 0 ||
            !set_no_wait(handle)) {
            emp_local_socket_close(&listener);
        }
    }
    return listener;
}

/* Makes the two connected sockets that cancel a wait. Both systems can wait for a socket, but not for a different object that
 * both have. No client knows the path of the listener. */
static bool open_cancel_sockets(emp_local_server_t *server, const char path[EMP_LOCAL_PATH_SIZE])
{
    emp_local_socket_t listener = listen_at(path);
    if (is_open(&listener)) {
        const struct sockaddr_un address = address_of(path);
        server->cancel.handle = open_handle();
        if (is_open(&server->cancel) && connect_handle((handle_t)server->cancel.handle, &address)) {
            server->cancelled.handle = accept_handle((handle_t)listener.handle);
        }
        emp_local_socket_close(&listener);
        (void)SDL_RemovePath(path); /* The next start of a process with this number removes the file. */
    }
    return is_open(&server->cancelled) && set_no_wait((handle_t)server->cancelled.handle);
}

emp_result_t emp_local_server_open(emp_local_server_t *server)
{
    *server = (emp_local_server_t){.listener = {NO_SOCKET}, .cancel = {NO_SOCKET}, .cancelled = {NO_SOCKET}};
    char folder[EMP_LOCAL_PATH_SIZE];
    char cancel_path[EMP_LOCAL_PATH_SIZE] = "";
    char path[EMP_LOCAL_PATH_SIZE] = "";
    if (!find_folder(folder) || !write_path(cancel_path, folder, emp_process_number(), ".cancel") ||
        !write_path(path, folder, emp_process_number(), SOCKET_FILE_END)) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    if (!make_folder(folder) || !open_cancel_sockets(server, cancel_path)) {
        emp_local_server_close(server);
        return EMP_ERROR_SYSTEM;
    }
    server->listener = listen_at(path);
    if (!is_open(&server->listener)) {
        emp_local_server_close(server);
        return EMP_ERROR_SYSTEM;
    }
    (void)memcpy(server->path, path, sizeof(path));
    return EMP_OK;
}

void emp_local_server_cancel(const emp_local_server_t *server)
{
    (void)send_bytes((handle_t)server->cancel.handle, "x", 1); /* It fails only if an older byte is there. */
}

void emp_local_server_close(emp_local_server_t *server)
{
    if (is_open(&server->listener)) {
        (void)SDL_RemovePath(server->path); /* After a failure, a client removes the file. */
    }
    emp_local_socket_close(&server->listener);
    emp_local_socket_close(&server->cancel);
    emp_local_socket_close(&server->cancelled);
}

emp_socket_result_t emp_local_server_accept(const emp_local_server_t *server, emp_local_socket_t *socket)
{
    socket->handle = NO_SOCKET;
    const emp_socket_result_t ready = wait_until_ready(&server->listener, POLLIN, server, UINT64_MAX);
    if (ready == EMP_SOCKET_CANCELLED) {
        return ready;
    }
    if (ready == EMP_SOCKET_OK) {
        socket->handle = accept_handle((handle_t)server->listener.handle);
    }
    if (is_open(socket) && set_no_wait((handle_t)socket->handle)) {
        return EMP_SOCKET_OK;
    }
    emp_local_socket_close(socket);
    /* If the system has no free sockets, the client still waits. Without a pause, the thread would use a full CPU core. */
    const emp_socket_result_t pause =
        wait_until_ready(&server->cancelled, POLLIN, NULL, emp_time_now() + PAUSE_AFTER_ERROR);
    return pause == EMP_SOCKET_OK ? EMP_SOCKET_CANCELLED : EMP_SOCKET_FAILED;
}

/* --- The list of the servers --- */

typedef struct server_list {
    uint32_t *processes;
    size_t count;
} server_list_t;

static SDL_EnumerationResult SDLCALL add_server(void *data, const char *folder, const char *name)
{
    (void)folder;
    server_list_t *list = data;
    char *end = NULL;
    const unsigned long process = SDL_strtoul(name, &end, 10);
    if (end != name && strcmp(end, SOCKET_FILE_END) == 0 && process > 0U && process <= UINT32_MAX) {
        list->processes[list->count] = (uint32_t)process;
        list->count++;
    }
    return list->count < EMP_LOCAL_SERVERS_MAX ? SDL_ENUM_CONTINUE : SDL_ENUM_SUCCESS;
}

size_t emp_local_servers(uint32_t processes[EMP_LOCAL_SERVERS_MAX])
{
    server_list_t list = {.processes = processes};
    char folder[EMP_LOCAL_PATH_SIZE];
    if (find_folder(folder) && is_safe_folder(folder)) {
        (void)SDL_EnumerateDirectory(folder, add_server, &list); /* Without the folder, no server ran before. */
    }
    return list.count;
}
