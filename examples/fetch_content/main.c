/* A window with one styled button. */

#include <empennage/empennage.h>

#include <stdio.h>
#include <stdlib.h>

static const emp_style_t page = {.flow = EMP_COLUMN, .items = EMP_CENTER, .justify = EMP_CENTER};

static const emp_style_t save_style = {
    .radius = EMP_RADIUS_FULL, .shadow = EMP_SHADOW_MD, .bg = EMP_EMERALD_700, .text_color = EMP_WHITE,
    .hover = {.bg = EMP_EMERALD_800},
    .pressed = {.bg = EMP_EMERALD_900},
};

static void save(lv_obj_t *button, void *user_data)
{
    (void)user_data;
    (void)emp_button_set_text(button, "Saved"); /* The log has the reason of an error. */
}

static emp_result_t run_app(void)
{
    emp_window_t *window = NULL;
    emp_result_t result = emp_window_open(&(emp_window_desc_t){.title = "Hello", .width = 320, .height = 200}, &window);
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_t *screen = emp_window_screen(window);
    result = emp_style_apply(screen, &page);
    if (result != EMP_OK) {
        return result;
    }
    const emp_button_desc_t save_button = {.text = "Save", .on_click = save, .style = &save_style};
    return emp_button_create(screen, &save_button) != NULL ? emp_run() : emp_last_error();
}

int main(void)
{
    /* The reason for the software renderer: this window uses 8 MB of memory, and with Vulkan, the default, 100 MB. */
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
