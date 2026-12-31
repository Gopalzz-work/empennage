/* The last messages of the log. The app keeps them only while the server runs, because the agent did not start the app and thus
 * cannot see its output. */

#include "mcp_private.h"

#include <emp_internal/memory.h>
#include <emp_internal/thread.h>
#include <empennage/limits.h>

#include <stdio.h>
#include <string.h>

enum {
    MESSAGES_MAX = 200,
    LEVEL_SIZE = 16
};

typedef struct message {
    emp_log_level_t level;
    char text[EMP_LOG_MESSAGE_MAX];
} message_t;

/* A wrong call of the app can write a message on a different thread (empennage/log.h), thus the monitor protects the values. */
static emp_monitor_t *monitor;
static message_t *messages; /* a ring. NULL: the app keeps no messages. */
static uint64_t kept_count;
static uint64_t last_number; /* It continues if the server starts again, thus the numbers of the agent stay correct. */

/* Message 1 has the first place. */
static message_t *message_at(uint64_t number)
{
    return &messages[(number - 1U) % MESSAGES_MAX];
}

static void keep_message(emp_log_level_t level, const char *text, void *user_data)
{
    (void)user_data;
    emp_monitor_lock(monitor);
    last_number++;
    kept_count += kept_count < MESSAGES_MAX ? 1U : 0U;
    message_t *message = message_at(last_number);
    message->level = level;
    (void)snprintf(message->text, sizeof(message->text), "%s", text);
    emp_monitor_unlock(monitor);
}

bool emp_mcp_log_start(void)
{
    monitor = emp_monitor_create();
    messages = emp_alloc_zeroed(MESSAGES_MAX, sizeof(*messages));
    kept_count = 0;
    if (monitor == NULL || messages == NULL || !emp_log_watch(keep_message, NULL)) {
        emp_mcp_log_stop();
        return false;
    }
    return true;
}

void emp_mcp_log_stop(void)
{
    emp_log_unwatch(keep_message, NULL);
    emp_monitor_destroy(monitor);
    monitor = NULL;
    emp_free(messages);
    messages = NULL;
    kept_count = 0;
}

/* Reads the argument "level". A call without it does not change the value. Returns false after an error. */
static bool read_level(emp_mcp_call_t *call, emp_log_level_t *level)
{
    char name[LEVEL_SIZE];
    if (!emp_mcp_read_text(call, "level", name, sizeof(name))) {
        return false;
    }
    if (strcmp(name, "warning") == 0) {
        *level = EMP_LOG_WARNING;
    } else if (strcmp(name, "error") == 0) {
        *level = EMP_LOG_ERROR;
    } else if (name[0] != '\0') {
        return emp_mcp_fail(call, "The level \"%s\" does not exist. Use error or warning.", name);
    }
    return true;
}

static void write_message(emp_json_writer_t *json, uint64_t number)
{
    static const char *const level_names[] = {
        [EMP_LOG_DEBUG] = "debug", [EMP_LOG_INFO] = "info", [EMP_LOG_WARNING] = "warning", [EMP_LOG_ERROR] = "error"};
    const message_t *message = message_at(number);
    emp_json_write_object(json);
    emp_json_write_key(json, "number");
    emp_json_write_number(json, (double)number);
    emp_json_write_key(json, "level");
    emp_json_write_text(json, level_names[message->level]);
    emp_json_write_key(json, "text");
    emp_json_write_text(json, message->text);
    emp_json_write_object_end(json);
}

static void write_log(emp_json_writer_t *json, double after, emp_log_level_t level)
{
    /* A number above the last one comes from an earlier run of the app. */
    const uint64_t known = after >= 1.0 && after <= (double)last_number ? (uint64_t)after : 0U;
    const uint64_t oldest = last_number - kept_count + 1U;
    const uint64_t first = known + 1U > oldest ? known + 1U : oldest;
    emp_json_write_object(json);
    emp_json_write_key(json, "messages");
    emp_json_write_array(json);
    for (uint64_t number = first; number <= last_number; number++) {
        if (message_at(number)->level >= level) {
            write_message(json, number);
        }
    }
    emp_json_write_array_end(json);
    emp_json_write_key(json, "lost");
    emp_json_write_number(json, (double)(first - known - 1U));
    emp_json_write_key(json, "last");
    emp_json_write_number(json, (double)last_number);
    emp_json_write_object_end(json);
}

void emp_mcp_get_log(emp_mcp_call_t *call)
{
    emp_log_level_t level = EMP_LOG_DEBUG;
    if (!read_level(call, &level)) {
        return;
    }
    const double after = emp_mcp_read_number(call, "after", 0.0);
    if (messages == NULL) { /* Only a test calls a tool without the server. */
        write_log(&call->answer->json, after, level);
        return;
    }
    emp_monitor_lock(monitor);
    write_log(&call->answer->json, after, level);
    emp_monitor_unlock(monitor);
}
