/* Runs the unchanged main.c of an example as a windowless app. A test includes this file, then main.c. The names below then
 * lead to this file: in place of the event loop, the test runs its checks. */

#ifndef RUN_EXAMPLE_H
#define RUN_EXAMPLE_H

#include <empennage/empennage.h>
#include <empennage/testkit.h>

/* The checks of the test. root is the screen of the app, and its window is the selected window of the testkit. */
static void check_app(lv_obj_t *root);

static emp_window_t *app_window;
static emp_config_t app_config; /* what the app gave to emp_start */

static emp_result_t start_example(const emp_config_t *config)
{
    app_config = config != NULL ? *config : (emp_config_t){0};
    return emp_test_start(&(emp_test_desc_t){.config = app_config});
}

static emp_result_t open_example(const emp_window_desc_t *desc, emp_window_t **window)
{
    const emp_result_t result = emp_window_open(desc, window);
    app_window = result == EMP_OK ? *window : NULL;
    return result == EMP_OK ? emp_test_select_window(app_window) : result;
}

static emp_result_t check_example(void)
{
    const emp_result_t result = emp_test_run(100);
    emp_check(result == EMP_OK, "the app runs");
    check_app(emp_window_screen(app_window));
    return result;
}

int run_example(void);

#define emp_start start_example
#define emp_window_open open_example
#define emp_run check_example
#define emp_stop emp_test_stop
#define main run_example

#endif
