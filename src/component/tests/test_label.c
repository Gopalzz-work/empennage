/* The label: descriptor, typography of the theme, text and errors. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <string.h>

static lv_obj_t *add_label(const emp_label_desc_t *desc)
{
    lv_obj_t *label = emp_label_create(emp_test_screen(), desc);
    emp_check(label != NULL, "the app creates a label");
    return label;
}

static int32_t height_of(const lv_obj_t *label)
{
    emp_check(emp_test_run(0) == EMP_OK, "the app shows the label");
    return lv_obj_get_height(label);
}

static void check_defaults(void)
{
    lv_obj_t *label = add_label(NULL);
    emp_check(strcmp(lv_label_get_text(label), "") == 0 && strcmp(emp_accessibility_name(label), "") == 0 &&
                  emp_accessibility_role(label) == EMP_ROLE_TEXT,
              "a label without a descriptor has an empty text and the role of a text");
    emp_check(lv_obj_get_group(label) == NULL && !lv_obj_is_clickable(label), "a label gets no keys and no clicks");
    lv_obj_delete(label);
}

static void check_text(void)
{
    char text[] = "Altitude";
    int user_data = 0;
    lv_obj_t *label = add_label(&(emp_label_desc_t){.text = text, .user_data = &user_data});
    (void)memset(text, 'x', sizeof(text) - 1U);
    emp_check(strcmp(lv_label_get_text(label), "Altitude") == 0 &&
                  strcmp(emp_accessibility_name(label), "Altitude") == 0,
              "the label copies the text, and its name is the text");
    emp_check(emp_label_set_text(label, lv_label_get_text(label) + 4) == EMP_OK &&
                  strcmp(lv_label_get_text(label), "tude") == 0 && strcmp(emp_accessibility_name(label), "tude") == 0,
              "the new text can be a part of the old one, and the name follows it");
    emp_check(emp_label_set_text(label, NULL) == EMP_OK && strcmp(lv_label_get_text(label), "") == 0,
              "NULL is an empty text");
    lv_obj_delete(label);

    label = add_label(&(emp_label_desc_t){.text = "ALT", .accessible_name = "Altitude"});
    emp_check(emp_label_set_text(label, "ALT 2") == EMP_OK && strcmp(emp_accessibility_name(label), "Altitude") == 0,
              "a name of the app does not follow the text");
    lv_obj_delete(label);
}

/* The theme of an app changes the size of each variant. */
static void check_typography(void)
{
    static const emp_theme_t large = {
        .name = "large",
        .base = &emp_theme_light,
        .tokens.text = {.sm = {.size = 40, .line_height = 50}, .xs = {.size = 40, .line_height = 50}},
    };
    lv_obj_t *body = add_label(&(emp_label_desc_t){.text = "Body"});
    lv_obj_t *caption = add_label(&(emp_label_desc_t){.text = "Caption", .variant = EMP_LABEL_CAPTION});
    lv_obj_t *title = add_label(&(emp_label_desc_t){.text = "Title", .variant = EMP_LABEL_TITLE});
    lv_obj_t *heading = add_label(&(emp_label_desc_t){.text = "Heading", .variant = EMP_LABEL_HEADING});
    const int32_t title_height = height_of(title);
    emp_check(title_height > height_of(heading) && height_of(heading) > height_of(body) &&
                  height_of(body) > height_of(caption),
              "the title is the largest label, and the caption is the smallest one");
    emp_check(emp_theme_set(&large) == EMP_OK && height_of(body) > title_height && height_of(caption) > title_height &&
                  height_of(title) == title_height,
              "the labels follow the text sizes of the theme");
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK, "the app uses the default theme again");
    lv_obj_clean(emp_test_screen());
}

static void check_app_style(void)
{
    static const emp_style_t narrow = {.w = 20};
    static const char text[] = "A long text uses more than one line in a narrow label.";
    const int32_t wide_height = height_of(add_label(&(emp_label_desc_t){.text = text}));
    lv_obj_t *label = add_label(&(emp_label_desc_t){.text = text, .style = &narrow});
    emp_check(height_of(label) > 2 * wide_height && lv_obj_get_width(label) == 80,
              "the style of the app sets the width, and the text continues on the next line");
    lv_obj_clean(emp_test_screen());
}

static void check_errors(void)
{
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    lv_obj_t *screen = emp_test_screen();
    emp_check(emp_label_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a label needs a parent");
    emp_check(emp_label_create(screen, &(emp_label_desc_t){.variant = (emp_label_variant_t)5}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a wrong variant is an error");
    emp_check(emp_label_create(screen, &(emp_label_desc_t){.style = &wrong}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a wrong style is an error");
    emp_check(lv_obj_get_child_count(screen) == 0U, "after an error, there is no new widget");
    emp_check(emp_label_set_text(NULL, "x") == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_label_set_text(screen, "x") == EMP_ERROR_INVALID_ARGUMENT,
              "a different widget is an error");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 640, .height = 480}) == EMP_OK, "the test app starts");
    check_defaults();
    check_text();
    check_typography();
    check_app_style();
    check_errors();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
