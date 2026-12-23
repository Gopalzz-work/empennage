/* The GPU driver resets while the app shows its UI. The renderer makes all of its objects again and draws full frames. The
 * widgets do not see the reset, thus each image is equal to the image without a reset. */

#include "image_data.h"

#include <emp_internal/gpu.h>
#include <emp_internal/platform.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <mimalloc.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    WIDTH = 480,
    HEIGHT = 400,
    FRAME_SIZE = WIDTH * HEIGHT * 4,
    REPAIR_TIME = 30, /* milliseconds. The frame with the error, the repair and the new frame */
    WINDOWS = 2
};

typedef struct app {
    emp_window_t *second; /* The first window is NULL for emp_test_select_window. */
    lv_obj_t *input;
    lv_obj_t *slider;
    lv_obj_t *checkbox;
    lv_obj_t *table;
    lv_obj_t *button;
    lv_obj_t *canvas;
    uint32_t change_count; /* the calls of the callbacks */
} app_t;

static image_data_t picture;
LV_DRAW_BUF_DEFINE_STATIC(canvas_buffer, 40, 30, LV_COLOR_FORMAT_ARGB8888);

/* --- Images --- */

/* Copies the last frame of a window. Returns false if the renderer has no valid frame. */
static bool capture(emp_window_t *window, uint8_t *pixels)
{
    if (emp_test_select_window(window) != EMP_OK) {
        return false;
    }
    lv_display_t *display = lv_obj_get_display(emp_test_screen());
    return emp_platform_renderer()->read_frame(display, pixels, FRAME_SIZE) == EMP_OK;
}

typedef struct images {
    uint8_t pixels[WINDOWS][FRAME_SIZE];
} images_t;

static images_t *capture_windows(const app_t *app)
{
    images_t *images = malloc(sizeof(*images));
    const bool captured = images != NULL && capture(NULL, images->pixels[0]) && capture(app->second, images->pixels[1]);
    emp_check(captured && emp_test_select_window(NULL) == EMP_OK, "each window has a valid frame");
    return images;
}

/* The function releases the images. */
static void check_equal(images_t *expected, images_t *actual, const char *description)
{
    emp_check(expected != NULL && actual != NULL && memcmp(expected, actual, sizeof(*expected)) == 0, description);
    free(expected);
    free(actual);
}

static void reset(void)
{
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(REPAIR_TIME) == EMP_OK, "the app runs after the reset");
}

/* --- Widgets --- */

static void write_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    (void)table;
    (void)user_data;
    (void)snprintf(text, size, column == 0U ? "Waypoint %u" : "%u ft", (unsigned int)(column == 0U ? row : row * 137U));
}

static void count_change(lv_obj_t *input, const char *text, void *user_data)
{
    (void)input;
    (void)text;
    app_t *app = user_data;
    app->change_count++;
}

static lv_obj_t *add_box(lv_obj_t *parent, const emp_style_t *style)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, style) == EMP_OK, "the box accepts the style");
    return box;
}

static void add_images(lv_obj_t *parent, app_t *app)
{
    static const emp_style_t row = {.flow = EMP_ROW, .gap = 3, .w = EMP_FIT, .h = EMP_FIT, .opacity = 60};
    static const emp_style_t clipped = {.w = 12, .h = 8, .radius = EMP_RADIUS_LG, .clip = EMP_CLIP_ROUNDED,
                                        .shadow = EMP_SHADOW_LG, .bg = EMP_PRIMARY};
    lv_obj_t *box = add_box(parent, &row);
    make_image(&picture, LV_COLOR_FORMAT_ARGB8888);
    lv_image_set_src(lv_image_create(box), &picture.image);
    LV_DRAW_BUF_INIT_STATIC(canvas_buffer);
    app->canvas = lv_canvas_create(box);
    lv_canvas_set_draw_buf(app->canvas, &canvas_buffer);
    lv_canvas_fill_bg(app->canvas, lv_color_hex(0x22C55E), LV_OPA_COVER);
    lv_obj_t *rounded = add_box(box, &clipped);
    lv_image_set_src(lv_image_create(rounded), &picture.image);
}

static void add_widgets(app_t *app)
{
    static const emp_style_t page = {.flow = EMP_COLUMN, .gap = 3, .pad = 4, .bg = EMP_BACKGROUND};
    static const emp_style_t table_style = {.h = 40};
    static const emp_table_column_t columns[] = {{.title = "Name"}, {.title = "Altitude"}};
    lv_obj_t *screen = emp_test_screen();
    emp_check(emp_style_apply(screen, &page) == EMP_OK, "the screen accepts the style");
    app->input = emp_text_input_create(
        screen, &(emp_text_input_desc_t){.accessible_name = "Route", .on_change = count_change, .user_data = app});
    app->slider = emp_slider_create(screen, &(emp_slider_desc_t){.accessible_name = "Speed", .value = 37});
    app->checkbox = emp_checkbox_create(screen, &(emp_checkbox_desc_t){.text = "Autopilot", .checked = true});
    app->button = emp_button_create(screen, &(emp_button_desc_t){.text = "Send"});
    add_images(screen, app);
    app->table = emp_table_create(screen, &(emp_table_desc_t){.columns = columns,
                                                              .column_count = 2,
                                                              .row_count = 5000,
                                                              .get_cell = write_cell,
                                                              .style = &table_style,
                                                              .accessible_name = "Route"});
}

static void open_app(app_t *app)
{
    *app = (app_t){0};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    add_widgets(app);
    emp_check(emp_window_open(&(emp_window_desc_t){.width = WIDTH, .height = HEIGHT}, &app->second) == EMP_OK &&
                  emp_test_select_window(app->second) == EMP_OK,
              "a second window opens");
    emp_check(emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "The second window"}) != NULL &&
                  emp_test_select_window(NULL) == EMP_OK,
              "the second window has a text");
    emp_check(emp_test_run(100) == EMP_OK, "the app runs");
}

static void close_app(void)
{
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

/* --- State of the widgets --- */

static void check_values(void)
{
    app_t app;
    open_app(&app);
    emp_check(emp_test_click(app.input) == EMP_OK && emp_test_text("EHAM to EGLL") == EMP_OK &&
                  emp_test_key(LV_KEY_LEFT, EMP_MODIFIER_SHIFT) == EMP_OK &&
                  emp_test_key(LV_KEY_LEFT, EMP_MODIFIER_SHIFT) == EMP_OK,
              "the user types a text and selects a part of it");
    emp_check(emp_table_set_selected(app.table, 3210) == EMP_OK && emp_test_run(300) == EMP_OK, "the table scrolls");
    const uint32_t changes = app.change_count;
    lv_obj_t *focused = lv_group_get_focused(lv_obj_get_group(app.input));
    images_t *images = capture_windows(&app);

    reset();
    check_equal(images, capture_windows(&app), "a reset does not change the images of the two windows");
    emp_check(strcmp(emp_text_input_text(app.input), "EHAM to EGLL") == 0 && app.change_count == changes,
              "a reset does not change the text");
    emp_check(focused == app.input && lv_group_get_focused(lv_obj_get_group(app.input)) == focused,
              "a reset does not change the focus");
    emp_check(emp_slider_value(app.slider) == 37.0 && emp_checkbox_is_checked(app.checkbox) &&
                  emp_table_selected(app.table) == 3210U,
              "a reset does not change the values");
    emp_check(emp_test_text("KK") == EMP_OK && strcmp(emp_text_input_text(app.input), "EHAM to EGKK") == 0,
              "the user continues with the same selection");
    close_app();
}

static void check_dialog(void)
{
    static const emp_dialog_button_t buttons[] = {{"Cancel", EMP_BUTTON_OUTLINE}, {"Delete", EMP_BUTTON_DANGER}};
    app_t app;
    open_app(&app);
    lv_obj_t *dialog = emp_dialog_create(
        emp_test_screen(),
        &(emp_dialog_desc_t){.title = "Delete the route?", .buttons = buttons, .button_count = 2, .dismissible = true});
    emp_check(dialog != NULL && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_run(100) == EMP_OK, "a dialog opens");
    images_t *images = capture_windows(&app);
    reset();
    check_equal(images, capture_windows(&app), "an open dialog stays");
    emp_check(emp_test_key(LV_KEY_ESC, 0) == EMP_OK && emp_test_run(100) == EMP_OK &&
                  lv_obj_get_child_count(lv_display_get_layer_top(lv_obj_get_display(emp_test_screen()))) == 0U,
              "the user closes the dialog after the reset");
    close_app();
}

/* The app can change these pixels at any time, and only the memory of the app has them. */
static void check_canvas(void)
{
    app_t app;
    open_app(&app);
    lv_canvas_fill_bg(app.canvas, lv_color_hex(0xEF4444), LV_OPA_COVER);
    emp_check(emp_test_run(20) == EMP_OK, "the app changes an image");
    images_t *images = capture_windows(&app);
    reset();
    check_equal(images, capture_windows(&app), "a changed image stays");
    close_app();
}

/* --- Times --- */

/* Returns the images of a transition after 90 ms. */
static images_t *run_transition(bool resets)
{
    app_t app;
    open_app(&app);
    lv_area_t area;
    lv_obj_get_coords(app.button, &area);
    emp_check(emp_test_mouse_move((float)area.x1 + 5.0F, (float)area.y1 + 5.0F) == EMP_OK && emp_test_run(40) == EMP_OK,
              "a transition starts");
    emp_check(!resets || emp_test_reset_gpu() == EMP_OK, "the driver resets");
    emp_check(emp_test_run(50) == EMP_OK, "the transition continues");
    images_t *images = capture_windows(&app);
    close_app();
    return images;
}

static void check_transition(void)
{
    images_t *images = run_transition(false);
    check_equal(images, run_transition(true), "a transition continues at the correct time");
}

/* Returns the images after some changes of the size. The size also changes in the frame that finds the reset, and during the
 * repair. */
static images_t *run_resize(bool resets)
{
    app_t app;
    open_app(&app);
    emp_check(emp_test_resize(300, 200) == EMP_OK && emp_test_run(20) == EMP_OK, "the user changes the size");
    emp_check(!resets || emp_test_reset_gpu() == EMP_OK, "the driver resets");
    emp_check(emp_test_resize(WIDTH, HEIGHT) == EMP_OK && emp_test_run(10) == EMP_OK &&
                  emp_test_resize(320, 220) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  emp_test_resize(WIDTH, HEIGHT) == EMP_OK && emp_test_run(REPAIR_TIME) == EMP_OK,
              "the user continues to change the size");
    images_t *images = capture_windows(&app);
    close_app();
    return images;
}

static void check_resize(void)
{
    images_t *images = run_resize(false);
    check_equal(images, run_resize(true), "the window shows the full UI in the last size");
}

static void check_new_window(void)
{
    app_t app;
    open_app(&app);
    images_t *images = capture_windows(&app);
    emp_check(emp_window_close(app.second) == EMP_OK && emp_test_reset_gpu() == EMP_OK, "the driver resets");
    emp_check(emp_window_open(&(emp_window_desc_t){.width = WIDTH, .height = HEIGHT}, &app.second) == EMP_OK &&
                  emp_test_select_window(app.second) == EMP_OK,
              "the app opens a window before the renderer sees the reset");
    emp_check(emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "The second window"}) != NULL &&
                  emp_test_run(REPAIR_TIME) == EMP_OK,
              "the app runs");
    check_equal(images, capture_windows(&app), "the new window shows its UI after the repair");

    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(0) == EMP_OK && emp_window_close(app.second) == EMP_OK &&
                  emp_test_run(REPAIR_TIME) == EMP_OK,
              "a window closes before the repair");
    emp_check(emp_test_reset_gpu() == EMP_OK, "the driver resets before the stop");
    close_app();
    open_app(&app);
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(0) == EMP_OK, "the frame before the stop finds the reset");
    close_app();
}

/* --- Memory --- */

static bool mi_cdecl add_area(const mi_heap_t *heap, const mi_heap_area_t *area, void *block, size_t size, void *user_data)
{
    (void)heap;
    (void)block;
    (void)size;
    size_t *used = user_data;
    *used += area->used * area->block_size;
    return true;
}

/* Returns the number of bytes that LVGL and Empennage use now. */
static size_t used_memory(void)
{
    size_t used = 0;
    emp_check(mi_heap_visit_blocks(mi_heap_main(), false, add_area, &used) && used > 0U, "mimalloc counts the memory");
    return used;
}

static void check_many_resets(void)
{
    enum { RESETS = 20, STABLE_TIME = 10000 /* milliseconds. The next error then starts a new series of tries. */ };
    app_t app;
    open_app(&app);
    images_t *images = capture_windows(&app);
    reset();
    const uint32_t gpu_allocations = emp_gpu_allocation_count();
    const size_t memory = used_memory();
    bool is_equal = true;
    for (int i = 0; i < RESETS; i++) {
        emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
        reset();
        is_equal = is_equal && emp_gpu_allocation_count() == gpu_allocations;
    }
    emp_check(is_equal, "the renderer needs the same GPU memory after each reset");
    emp_check(used_memory() == memory, "the renderer needs the same CPU memory after each reset");
    check_equal(images, capture_windows(&app), "many resets do not change the images");
    const uint64_t allocations = emp_test_own_allocation_count();
    for (int i = 0; i < 20; i++) {
        emp_check(emp_slider_set_value(app.slider, 40 + i) == EMP_OK && emp_test_run(10) == EMP_OK, "the UI changes");
    }
    emp_check(emp_test_own_allocation_count() == allocations, "a steady frame after a reset allocates nothing");
    close_app();
}

int main(void)
{
    check_values();
    check_dialog();
    check_canvas();
    check_transition();
    check_resize();
    check_new_window();
    check_many_resets();
    return emp_check_exit_code();
}
