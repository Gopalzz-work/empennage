/* Three windows with the display scales 1, 1.25 and 2 share the glyph texture and the theme. The images of one window alone
 * and of three windows are equal. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

enum { WIDTH = 180, HEIGHT = 120, SCALES = 3 };

typedef struct view {
    emp_window_t *window; /* NULL: the first window */
    float scale;
    const char *light_image;
    const char *dark_image;
} view_t;

static view_t views[SCALES] = {
    {.scale = 1.0F, .light_image = "windows_100", .dark_image = "windows_100_dark"},
    {.scale = 1.25F, .light_image = "windows_125", .dark_image = "windows_125_dark"},
    {.scale = 2.0F, .light_image = "windows_200", .dark_image = "windows_200_dark"},
};

/* --- Widgets --- */

static lv_obj_t *add_label(lv_obj_t *parent, const emp_style_t *style, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    emp_check(emp_style_apply(label, style) == EMP_OK, "the label accepts the style");
    lv_label_set_text(label, text);
    return label;
}

/* The windows have the same widgets, thus they need the same characters in different sizes. */
static void add_widgets(void)
{
    static const emp_style_t page = {.bg = EMP_BACKGROUND, .pad = 3, .gap = 1.5F, .flow = EMP_COLUMN};
    static const emp_style_t title = {.font = EMP_FONT_SANS, .text_size = EMP_TEXT_XL, .text_color = EMP_FOREGROUND};
    static const emp_style_t small = {.font = EMP_FONT_SANS, .text_size = EMP_TEXT_XS,
                                      .text_color = EMP_MUTED_FOREGROUND};
    static const emp_style_t button = {.bg = EMP_PRIMARY, .radius = EMP_RADIUS_MD, .pad_x = 3, .pad_y = 1.5F, .w = EMP_FIT,
                                       .h = EMP_FIT};
    static const emp_style_t button_text = {.font = EMP_FONT_SANS, .text_size = EMP_TEXT_SM,
                                            .text_color = EMP_PRIMARY_FOREGROUND};
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    lv_obj_remove_style_all(screen);
    emp_check(emp_style_apply(screen, &page) == EMP_OK, "the screen accepts the style");
    (void)add_label(screen, &title, "Empennage");
    (void)add_label(screen, &small, "Altitude 35,000 ft");
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &button) == EMP_OK, "the button accepts the style");
    (void)add_label(box, &button_text, "Save changes");
}

/* --- Checks --- */

/* Each window draws all of its pixels again, thus it reads all of its glyphs from the texture. */
static void check_images(bool dark)
{
    for (int i = 0; i < SCALES; i++) {
        emp_check(emp_test_select_window(views[i].window) == EMP_OK, "the test selects a window");
        (void)lv_obj_invalidate(emp_test_screen());
        emp_check_image(dark ? views[i].dark_image : views[i].light_image);
    }
}

static void check_one_window(void)
{
    for (int i = 0; i < SCALES; i++) {
        emp_check(emp_test_set_scale(views[i].scale) == EMP_OK, "the window changes its scale");
        add_widgets();
        emp_check_image(views[i].light_image);
    }
}

static void open_windows(void)
{
    const emp_window_desc_t desc = {.width = WIDTH, .height = HEIGHT};
    for (int i = 0; i < SCALES; i++) {
        emp_check(i == 0 || emp_window_open(&desc, &views[i].window) == EMP_OK, "a window opens");
        emp_check(emp_test_select_window(views[i].window) == EMP_OK && emp_test_set_scale(views[i].scale) == EMP_OK,
                  "the window has its own scale");
        add_widgets();
    }
}

static void check_new_scale(void)
{
    static const float scales[] = {1.5F, 2.0F, 1.0F};
    for (size_t i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
        emp_check(emp_test_select_window(NULL) == EMP_OK && emp_test_set_scale(scales[i]) == EMP_OK &&
                      emp_test_run(0) == EMP_OK,
                  "one window moves to a different monitor");
        for (int k = 1; k < SCALES; k++) {
            emp_check(emp_test_select_window(views[k].window) == EMP_OK, "the test selects a different window");
            (void)lv_obj_invalidate(emp_test_screen());
            emp_check_image(views[k].light_image);
        }
    }
    check_images(false);
}

/* The next frame of each window shows the new theme. */
static void check_theme(const emp_theme_t *theme, bool dark)
{
    emp_check(emp_test_run(100) == EMP_OK, "the windows show all changes");
    const uint32_t frames = emp_test_frame_count();
    emp_check(emp_theme_set(theme) == EMP_OK && emp_test_run(0) == EMP_OK, "the app changes the theme");
    emp_check(emp_test_frame_count() == frames + SCALES, "each window draws one frame");
    emp_check(emp_test_run(100) == EMP_OK && emp_test_frame_count() == frames + SCALES,
              "the first frame shows the full theme, thus no window draws more frames");
    check_images(dark);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    check_one_window();
    open_windows();
    check_images(false);
    check_new_scale();
    check_theme(&emp_theme_dark, true);
    check_theme(&emp_theme_light, false);
    emp_check(emp_window_close(views[1].window) == EMP_OK && emp_test_select_window(views[2].window) == EMP_OK,
              "one window closes");
    (void)lv_obj_invalidate(emp_test_screen());
    emp_check_image(views[2].light_image);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
