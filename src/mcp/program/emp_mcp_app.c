#include "program_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/thread.h>
#include <empennage/version.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    START_TIME = 5000, /* milliseconds */
    LOOK_TIME = 100,
    SEND_TIME = 2000,
    GREET_TIME = 1000, /* for all apps together */
    /* An app that has a call of a different agent answers after this call. */
    REPLY_TIME = EMP_MCP_ANSWER_TIME + 2000
};

/* Reads the first message of the app. */
static bool read_app(const char *text, size_t length, emp_mcp_app_t *app)
{
    emp_mcp_item_t version;
    if (!emp_mcp_is_object(text, length) || !emp_mcp_find_text(text, length, "app", app->name, sizeof(app->name)) ||
        !emp_mcp_find_item(text, length, "version", &version) || version.kind != EMP_JSON_NUMBER) {
        return false;
    }
    app->version = (int)strtol(version.text, NULL, 10);
    return true;
}

/* Reads the first message of an app that accepted the connection. Returns false if the app stops now. */
static bool greet_app(const emp_local_socket_t *socket, uint32_t milliseconds, emp_mcp_app_t *app)
{
    char *text = NULL;
    size_t length = 0;
    const emp_socket_wait_t wait = {.milliseconds = milliseconds};
    const emp_socket_result_t result = emp_local_socket_receive(socket, EMP_MCP_REQUEST_MAX, wait, &text, &length);
    if (result == EMP_SOCKET_TIME_UP) {
        app->state = EMP_MCP_APP_BUSY;
        return true;
    }
    const bool is_app = result == EMP_SOCKET_OK && read_app(text, length, app);
    emp_free(text);
    if (is_app) {
        app->state = app->version == EMP_VERSION ? EMP_MCP_APP_READY : EMP_MCP_APP_OTHER_VERSION;
    }
    return is_app;
}

/* Connects to all apps first. Thus an app that a debugger stopped does not add its time to that of the others. */
static size_t look_for_apps(emp_mcp_app_t apps[EMP_LOCAL_SERVERS_MAX])
{
    uint32_t processes[EMP_LOCAL_SERVERS_MAX];
    emp_local_socket_t sockets[EMP_LOCAL_SERVERS_MAX];
    emp_socket_result_t results[EMP_LOCAL_SERVERS_MAX];
    const size_t process_count = emp_local_servers(processes);
    for (size_t i = 0; i < process_count; i++) {
        results[i] = emp_local_socket_connect(processes[i], &sockets[i]);
    }
    const uint64_t end = emp_time_now() + GREET_TIME;
    size_t count = 0;
    for (size_t i = 0; i < process_count; i++) {
        apps[count] = (emp_mcp_app_t){.process = processes[i], .state = EMP_MCP_APP_BUSY};
        bool is_app = results[i] == EMP_SOCKET_TIME_UP;
        if (results[i] == EMP_SOCKET_OK) {
            const uint64_t now = emp_time_now();
            is_app = greet_app(&sockets[i], now < end ? (uint32_t)(end - now) : 0U, &apps[count]);
        }
        count += is_app ? 1U : 0U;
        emp_local_socket_close(&sockets[i]);
    }
    return count;
}

static bool is_selected(const emp_mcp_app_t *app, const char *selected)
{
    char process[16];
    (void)snprintf(process, sizeof(process), "%u", (unsigned int)app->process);
    return selected[0] == '\0' || strcmp(selected, process) == 0 || strcmp(selected, app->name) == 0;
}

static bool any_selected(const emp_mcp_app_t *apps, size_t count, const char *selected)
{
    bool found = false;
    for (size_t i = 0; i < count; i++) {
        found = found || is_selected(&apps[i], selected);
    }
    return found;
}

size_t emp_mcp_find_apps(const char *selected, emp_mcp_app_t apps[EMP_LOCAL_SERVERS_MAX])
{
    const uint64_t end = emp_time_now() + START_TIME;
    size_t count = look_for_apps(apps);
    while (!any_selected(apps, count, selected) && emp_time_now() < end) { /* The time limits the loop. */
        emp_time_sleep(LOOK_TIME);
        count = look_for_apps(apps);
    }
    return count;
}

/* --- A call --- */

/* Adds a text to the error. A text that is too long loses its end. */
static void add_error(emp_mcp_reply_t *reply, const char *format, ...) EMP_PRINTF_ARGUMENTS;

static void add_error(emp_mcp_reply_t *reply, const char *format, ...)
{
    const size_t length = strlen(reply->error);
    va_list arguments;
    va_start(arguments, format);
    (void)vsnprintf(reply->error + length, sizeof(reply->error) - length, format, arguments);
    va_end(arguments);
}

/* Returns the only app that the agent can mean, or NULL and an error. */
static const emp_mcp_app_t *select_app(const char *selected, const emp_mcp_app_t *apps, size_t count, emp_mcp_reply_t *reply)
{
    const emp_mcp_app_t *found = NULL;
    size_t found_count = 0;
    for (size_t i = 0; i < count; i++) {
        if (is_selected(&apps[i], selected)) {
            found = &apps[i];
            found_count++;
        }
    }
    if (found_count == 1U) {
        return found;
    }
    if (count == 0U) {
        add_error(reply, "No app runs. Start the app, then try again. The app must call emp_mcp_start.");
        return NULL;
    }
    if (found_count == 0U) {
        add_error(reply, "The app \"%s\" does not run.", selected);
    } else {
        add_error(reply, "More than one app runs. Set the argument \"app\" to a process number.");
    }
    for (size_t i = 0; i < count; i++) {
        add_error(reply, "%s %u (%s)", i == 0U ? " These apps run:" : ",", (unsigned int)apps[i].process,
                  apps[i].name[0] != '\0' ? apps[i].name : "does not answer");
    }
    add_error(reply, ".");
    return NULL;
}

static emp_socket_result_t send_call(const emp_local_socket_t *socket, const char *tool, const emp_mcp_item_t *arguments)
{
    emp_json_writer_t json = emp_json_writer_open(EMP_MCP_REQUEST_MAX);
    emp_json_write_object(&json);
    emp_json_write_key(&json, "tool");
    emp_json_write_text(&json, tool);
    emp_json_write_key(&json, "arguments");
    emp_json_write_value(&json, arguments->text, arguments->length);
    emp_json_write_object_end(&json);
    const emp_result_t written = emp_json_writer_result(&json);
    emp_socket_result_t result = written == EMP_ERROR_LIMIT_REACHED ? EMP_SOCKET_TOO_LONG : EMP_SOCKET_FAILED;
    if (written == EMP_OK) {
        json.text[json.length] = '\n'; /* This byte replaces the terminator. */
        result = emp_local_socket_send(socket, json.text, json.length + 1U, (emp_socket_wait_t){.milliseconds = SEND_TIME});
    }
    emp_free(json.text);
    return result;
}

/* Does the call on an open connection. */
static void call(const emp_local_socket_t *socket, const char *tool, const emp_mcp_item_t *arguments, emp_mcp_reply_t *reply)
{
    emp_socket_result_t result = send_call(socket, tool, arguments);
    if (result == EMP_SOCKET_OK) {
        const emp_socket_wait_t wait = {.milliseconds = REPLY_TIME};
        result = emp_local_socket_receive(socket, EMP_MCP_ANSWER_MAX, wait, &reply->text, &reply->length);
    }
    if (result == EMP_SOCKET_CLOSED) {
        add_error(reply, "The app ended during the call. Start the app, then try again.");
    } else if (result == EMP_SOCKET_TIME_UP) {
        add_error(reply, "The app does not answer.");
    } else if (result == EMP_SOCKET_TOO_LONG) {
        add_error(reply, "The message is too long.");
    } else if (result != EMP_SOCKET_OK) {
        add_error(reply, "The connection to the app failed.");
    } else if (!emp_mcp_is_object(reply->text, reply->length)) {
        add_error(reply, "The answer of the app is not correct.");
    }
}

static void write_version(char text[32], int version)
{
    (void)snprintf(text, 32, "%d.%d.%d", version / 1000000, version / 1000 % 1000, version % 1000);
}

void emp_mcp_call_app(const char *selected, const char *tool, const emp_mcp_item_t *arguments, emp_mcp_reply_t *reply)
{
    *reply = (emp_mcp_reply_t){.error = ""};
    emp_mcp_app_t apps[EMP_LOCAL_SERVERS_MAX];
    const size_t count = emp_mcp_find_apps(selected, apps);
    const emp_mcp_app_t *found = select_app(selected, apps, count, reply);
    if (found == NULL) {
        return;
    }
    emp_mcp_app_t app = *found;
    emp_local_socket_t socket;
    const emp_socket_result_t connected = emp_local_socket_connect(app.process, &socket);
    if (connected == EMP_SOCKET_TIME_UP) {
        app.state = EMP_MCP_APP_BUSY;
    } else if (connected != EMP_SOCKET_OK || !greet_app(&socket, REPLY_TIME, &app)) {
        add_error(reply, "The app ended. Start the app, then try again.");
        emp_local_socket_close(&socket);
        return;
    }
    if (app.state == EMP_MCP_APP_BUSY) {
        add_error(reply, "The app does not answer. A debugger can stop it, or it has a call of a different agent.");
    } else if (app.state == EMP_MCP_APP_OTHER_VERSION) {
        char app_version[32];
        char own_version[32];
        write_version(app_version, app.version);
        write_version(own_version, EMP_VERSION);
        add_error(reply, "The app has Empennage %s, but the program empennage_mcp has %s. Build both from the same version.",
                  app_version, own_version);
    } else {
        call(&socket, tool, arguments, reply);
    }
    reply->app = app;
    emp_local_socket_close(&socket);
}
