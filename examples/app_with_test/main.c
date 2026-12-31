/* A window with a label and a button. */

#include "ui.h"

#include <stdio.h>
#include <stdlib.h>

static emp_result_t run_app(void)
{
    emp_window_t *window = NULL;
    const emp_window_desc_t desc = {.title = "App with a test", .width = 320, .height = 200};
    emp_result_t result = emp_window_open(&desc, &window);
    if (result == EMP_OK) {
        result = create_ui(emp_window_screen(window));
    }
    return result == EMP_OK ? emp_run() : result;
}

int main(void)
{
    emp_result_t result = emp_start(NULL);
    if (result == EMP_OK) {
        result = run_app();
        (void)emp_stop(); /* It can fail only before emp_start or on a different thread. */
    }
    if (result != EMP_OK) {
        (void)fprintf(stderr, "The app stopped: %s\n", emp_result_text(result));
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
