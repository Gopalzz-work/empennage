/* The window of the app. ui.c makes the content. */

#include "ui.h"

#ifdef STARTER_DEVTOOLS
#include <empennage/devtools.h>
#include <empennage/mcp.h>
#endif

#include <stdio.h>
#include <stdlib.h>

static emp_result_t run_app(void)
{
    emp_window_t *window = NULL;
    const emp_window_desc_t desc = {.title = "Starter", .width = 360, .height = 320};
    emp_result_t result = emp_window_open(&desc, &window);
    if (result != EMP_OK) {
        return result;
    }
#ifdef STARTER_DEVTOOLS
    /* F12 opens the inspector, and a coding agent can see the app. After an error, the app continues, and the log has the
     * reason. */
    (void)emp_inspector_start(0);
    (void)emp_mcp_start("Starter");
#endif
    result = create_ui(emp_window_screen(window));
    return result == EMP_OK ? emp_run() : result;
}

int main(void)
{
    /* The software renderer: a small window uses 8 MB with it, and 100 MB with Vulkan on Windows. */
    emp_result_t result = emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE});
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
