/* The sample test: a test clicks a button of LVGL and sees the result. */

#include <empennage/testkit.h>
#include <lvgl.h>

typedef struct app {
    unsigned int clicks;
    lv_obj_t *label;
} app_t;

static void count_click(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    app->clicks++;
    lv_label_set_text(app->label, "Clicked");
}

int main(void)
{
    app_t app = {0};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");

    lv_obj_t *button = lv_button_create(emp_test_screen());
    lv_obj_set_size(button, 120, 40);
    lv_obj_center(button);
    app.label = lv_label_create(button);
    lv_label_set_text(app.label, "Click me");
    lv_obj_center(app.label);
    emp_check(lv_obj_add_event_cb(button, count_click, LV_EVENT_CLICKED, &app) != NULL, "the button accepts a callback");

    emp_check(emp_test_run(100) == EMP_OK, "the app runs");
    emp_check(lv_obj_get_x(button) == 100 && lv_obj_get_y(button) == 100, "the button is in the center");

    emp_check(emp_test_click(button) == EMP_OK, "the test clicks the button");
    emp_check(app.clicks == 1U, "the callback of the button runs one time");

    emp_check(emp_test_run(100) == EMP_OK, "the app runs after the click");
    emp_check_image("button_clicked");

    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
