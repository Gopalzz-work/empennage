/* A counter with a card, two buttons and a switch for the dark theme. */

#include <empennage/empennage.h>

#include <stdio.h>
#include <stdlib.h>

typedef struct counter {
    int value;
    lv_obj_t *label;
} counter_t;

static const emp_style_t page = {.flow = EMP_COLUMN, .items = EMP_CENTER, .justify = EMP_CENTER};

/* The colors are design tokens, thus the card follows the theme. */
static const emp_style_t card = {
    .flow = EMP_COLUMN, .gap = 4, .pad = 6, .w = 72, .h = EMP_FIT,
    .radius = EMP_RADIUS_LG, .shadow = EMP_SHADOW_MD, .bg = EMP_CARD, .text_color = EMP_CARD_FOREGROUND,
    .border = 1, .border_color = EMP_BORDER,
};

static const emp_style_t row = {.flow = EMP_ROW, .items = EMP_CENTER, .gap = 2, .w = EMP_FULL};

static const emp_style_t wide = {.grow = 1};

static void change(counter_t *counter, int difference)
{
    char text[32];
    counter->value += difference;
    (void)snprintf(text, sizeof(text), "%d", counter->value);
    (void)emp_label_set_text(counter->label, text); /* The log has the reason of an error. */
}

static void add(lv_obj_t *button, void *user_data)
{
    (void)button;
    change(user_data, 1);
}

static void subtract(lv_obj_t *button, void *user_data)
{
    (void)button;
    change(user_data, -1);
}

static void select_theme(lv_obj_t *widget, bool dark, void *user_data)
{
    (void)widget;
    (void)user_data;
    (void)emp_theme_set(dark ? &emp_theme_dark : &emp_theme_light);
}

static emp_result_t create_ui(lv_obj_t *screen, counter_t *counter)
{
    const emp_result_t result = emp_style_apply(screen, &page);
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_t *box = emp_box_create(screen, &(emp_box_desc_t){.style = &card});
    if (box == NULL) {
        return emp_last_error();
    }
    counter->label = emp_label_create(box, &(emp_label_desc_t){.text = "0", .variant = EMP_LABEL_TITLE});
    lv_obj_t *buttons = emp_box_create(box, &(emp_box_desc_t){.style = &row});
    if (counter->label == NULL || buttons == NULL) {
        return emp_last_error();
    }
    const emp_button_desc_t minus = {.text = "Subtract", .variant = EMP_BUTTON_OUTLINE, .on_click = subtract,
                                     .style = &wide, .user_data = counter};
    const emp_button_desc_t plus = {.text = "Add", .on_click = add, .style = &wide, .user_data = counter};
    const bool created =
        emp_button_create(buttons, &minus) != NULL && emp_button_create(buttons, &plus) != NULL &&
        emp_switch_create(box, &(emp_switch_desc_t){.text = "Dark theme", .on_change = select_theme}) != NULL;
    return created ? EMP_OK : emp_last_error(); /* Only the create functions use emp_last_error. */
}

static emp_result_t run_app(void)
{
    counter_t counter = {0};
    emp_window_t *window = NULL;
    const emp_window_desc_t desc = {.title = "Counter", .width = 400, .height = 300};
    emp_result_t result = emp_window_open(&desc, &window);
    if (result == EMP_OK) {
        result = create_ui(emp_window_screen(window), &counter);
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
