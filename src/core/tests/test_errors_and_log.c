/* An app can name each error and receive the log messages. */

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <empennage/core.h>
#include <empennage/limits.h>
#include <empennage/log.h>
#include <empennage/testkit.h>
#include <stdbool.h>
#include <string.h>

typedef struct received {
    unsigned int count;
    emp_log_level_t level;
    char message[EMP_LOG_MESSAGE_MAX];
} received_t;

static void receive(emp_log_level_t level, const char *message, void *user_data)
{
    received_t *received = user_data;
    received->count++;
    received->level = level;
    (void)strncpy(received->message, message, sizeof(received->message) - 1U);
}

static void check_result_text(void)
{
    bool all_different = true;
    const char *unknown = emp_result_text((emp_result_t)-1);
    for (int i = EMP_OK; i <= EMP_ERROR_GPU_LOST; i++) {
        const char *text = emp_result_text((emp_result_t)i);
        for (int j = EMP_OK; j < i; j++) {
            all_different = all_different && strcmp(text, emp_result_text((emp_result_t)j)) != 0;
        }
        all_different = all_different && strcmp(text, unknown) != 0;
    }
    emp_check(all_different, "each error code has its own text");
    emp_check(strcmp(emp_result_text((emp_result_t)(EMP_ERROR_GPU_LOST + 1)), unknown) == 0,
              "a value after the last error code has the text of an unknown error");
}

static void check_log(void)
{
    received_t received = {0};
    emp_log_set(receive, &received);
    emp_log(EMP_LOG_WARNING, "%d of %s", 7, "ten");
    emp_check(received.count == 1U && received.level == EMP_LOG_WARNING, "the log function of the app gets the message");
    emp_check(strcmp(received.message, "7 of ten") == 0, "the message contains the values");

    char long_text[EMP_LOG_MESSAGE_MAX * 2];
    (void)memset(long_text, 'a', sizeof(long_text) - 1U);
    long_text[sizeof(long_text) - 1U] = '\0';
    emp_log(EMP_LOG_ERROR, "%s", long_text);
    emp_check(received.count == 2U && strlen(received.message) == EMP_LOG_MESSAGE_MAX - 1U,
              "a long message is cut");

    emp_log_set(NULL, NULL);
    emp_log(EMP_LOG_DEBUG, "The default function does not print this message.");
    emp_check(received.count == 2U, "the app can remove its log function");
}

static void check_log_watch(void)
{
    received_t received = {0};
    received_t watched = {0};
    emp_log_set(receive, &received);
    emp_log_watch(receive, &watched);
    emp_log(EMP_LOG_ERROR, "%d", 7);
    emp_check(watched.count == 1U && watched.level == EMP_LOG_ERROR && strcmp(watched.message, "7") == 0,
              "a watch function gets the message");
    emp_check(received.count == 1U, "the log function of the app gets the same message");

    emp_log_watch(NULL, NULL);
    emp_log(EMP_LOG_ERROR, "%d", 8);
    emp_check(watched.count == 1U && received.count == 2U, "a removed watch function gets no message");
    emp_log_set(NULL, NULL);
}

static void check_last_error(void)
{
    emp_error_set(EMP_ERROR_INVALID_ARGUMENT);
    emp_check(emp_last_error() == EMP_ERROR_INVALID_ARGUMENT, "the last error stays available");
}

int main(void)
{
    check_result_text();
    check_log();
    check_log_watch();
    check_last_error();
    return emp_check_exit_code();
}
