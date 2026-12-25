/* An app for test_program.c. Arguments: the name, and what the app does. */

#include "../message_private.h"

#include <emp_internal/local_socket.h>
#include <emp_internal/thread.h>
#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/mcp.h>

#include <stdlib.h>
#include <string.h>

enum { LIFE_TIME = 100000 /* milliseconds. If the test crashes, the app ends itself. */ };

static void end_app(lv_timer_t *timer)
{
    (void)timer;
    (void)emp_quit(); /* It cannot fail here, because the event loop runs. */
}

static bool run_app(const char *name, bool is_blocked)
{
    emp_window_t *window = NULL;
    if (emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE}) != EMP_OK ||
        emp_window_open(&(emp_window_desc_t){.title = name, .width = 320, .height = 240}, &window) != EMP_OK ||
        emp_button_create(emp_window_screen(window), &(emp_button_desc_t){.text = name}) == NULL ||
        emp_inspector_start(0) != EMP_OK || emp_mcp_start(name) != EMP_OK) {
        return false;
    }
    if (is_blocked) {
        emp_time_sleep(LIFE_TIME); /* The UI thread handles no message. */
    }
    if (lv_timer_create(end_app, LIFE_TIME, NULL) == NULL) {
        return false;
    }
    const emp_result_t result = emp_run();
    return emp_stop() == EMP_OK && result == EMP_OK;
}

/* Acts as an app with a different version of Empennage. */
static bool run_old_app(void)
{
    static const char text[] = "{\"app\":\"Old\",\"version\":2000003}\n";
    static emp_local_server_t server;
    if (emp_local_server_open(&server) != EMP_OK) {
        return false;
    }
    const uint64_t end = emp_time_now() + LIFE_TIME;
    while (emp_time_now() < end) {
        emp_local_socket_t socket;
        if (emp_local_server_accept(&server, &socket) == EMP_SOCKET_OK) {
            (void)emp_local_socket_send(&socket, text, strlen(text), (emp_socket_wait_t){.milliseconds = 1000});
        }
        emp_local_socket_close(&socket);
    }
    return true;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        return EXIT_FAILURE;
    }
    const bool is_correct = strcmp(argv[2], "old") == 0 ? run_old_app() : run_app(argv[1], strcmp(argv[2], "blocked") == 0);
    return is_correct ? EXIT_SUCCESS : EXIT_FAILURE;
}
