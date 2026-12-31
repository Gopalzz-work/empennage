/* The gallery app: each component of Empennage in each variant, size and state. F12 opens the inspector, if the build has
 * the devtools. A coding agent can see and change the app, if the build has the MCP server. */

#include "gallery.h"

#ifdef GALLERY_DEVTOOLS
#include <empennage/devtools.h>
#endif
#ifdef GALLERY_MCP
#include <empennage/mcp.h>
#endif

#include <stdio.h>
#include <stdlib.h>

/* gallery must stay valid until the window closes. */
static emp_result_t run(gallery_t *gallery)
{
    static const emp_window_desc_t desc = {
        .title = "Empennage gallery", .width = 1100, .height = 760, .min_width = 360, .min_height = 320};
    emp_window_t *window = NULL;
    emp_result_t result = emp_window_open(&desc, &window);
    if (result != EMP_OK) {
        return result;
    }
#ifdef GALLERY_DEVTOOLS
    result = emp_inspector_start(EMP_KEY_F12);
    if (result != EMP_OK) {
        return result;
    }
#endif
#ifdef GALLERY_MCP
    /* The gallery has no real actions, thus an agent can also click and type. After an error, the gallery continues, and the log
     * has the reason. */
    (void)emp_mcp_start_with(&(emp_mcp_desc_t){.name = "Empennage gallery", .allow_input = true});
#endif
    result = gallery_create(gallery, emp_window_screen(window));
    return result == EMP_OK ? emp_run() : result;
}

int main(void)
{
    gallery_t gallery;
    emp_result_t result = emp_start(NULL);
    if (result == EMP_OK) {
        result = run(&gallery);
        const emp_result_t stopped = emp_stop();
        result = result == EMP_OK ? stopped : result;
    }
    if (result != EMP_OK) {
        (void)fprintf(stderr, "The gallery stopped: %s\n", emp_result_text(result));
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
