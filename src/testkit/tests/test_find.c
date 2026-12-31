/* A test finds the widgets of a UI that a different file made. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

/* All messages of one search, one in each line. */
static char messages[4096];

static void keep_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    const size_t length = strlen(messages);
    if (level == EMP_LOG_ERROR) {
        (void)snprintf(messages + length, sizeof(messages) - length, "%s\n", message);
    }
}

/* Returns true if the search finds nothing and writes exactly these messages. */
static bool fails_with(lv_obj_t *root, emp_role_t role, const char *name, const char *expected)
{
    messages[0] = '\0';
    emp_log_set(keep_message, NULL);
    const bool is_missing = emp_test_find(root, role, name) == NULL;
    emp_log_set(NULL, NULL);
    const bool is_equal = strcmp(messages, expected) == 0;
    if (!is_equal) {
        (void)fprintf(stderr, "The log has:\n%s", messages);
    }
    return is_missing && is_equal;
}

static void check_one_match(void)
{
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_t *label = emp_label_create(box, &(emp_label_desc_t){.text = "Save"});
    lv_obj_t *button = emp_button_create(box, &(emp_button_desc_t){.text = "Save"});
    lv_obj_t *icon = emp_button_create(box, &(emp_button_desc_t){.accessible_name = "Close"});
    lv_obj_t *image = lv_obj_create(box);
    emp_check(emp_accessibility_set(image, EMP_ROLE_BUTTON, "Logo") == EMP_OK, "the app has a widget of its own");

    emp_check(button != NULL && emp_test_find(emp_test_screen(), EMP_ROLE_BUTTON, "Save") == button,
              "the test finds a button in a box by its text");
    emp_check(label != NULL && emp_test_find(emp_test_screen(), EMP_ROLE_TEXT, "Save") == label,
              "a label with the same text has a different role");
    emp_check(icon != NULL && emp_test_find(box, EMP_ROLE_BUTTON, "Close") == icon, "accessible_name is also a name");
    emp_check(emp_test_find(box, EMP_ROLE_BUTTON, "Logo") == image, "the test finds a widget of the app");
    emp_check(emp_test_find(button, EMP_ROLE_BUTTON, "Save") == button, "the root is a part of the search");
    emp_check(emp_label_set_text(label, "Saved") == EMP_OK &&
                  emp_test_find(box, EMP_ROLE_TEXT, "Saved") == label &&
                  strcmp(emp_accessibility_name(label), "Saved") == 0,
              "the name of a label is its new text");
    lv_obj_delete(box);
}

static lv_obj_t *add_button(lv_obj_t *parent, const char *text, int32_t x, int32_t y)
{
    lv_obj_t *button = emp_button_create(parent, &(emp_button_desc_t){.text = text});
    lv_obj_set_pos(button, x, y); /* display pixels */
    return button;
}

static void check_no_match(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_t *save = add_button(screen, "Save all", 20, 40);
    lv_obj_t *label = emp_label_create(screen, &(emp_label_desc_t){.text = "Save"});
    lv_obj_t *other = emp_label_create(screen, &(emp_label_desc_t){.text = "Other"});
    lv_obj_set_pos(label, 0, 200);
    lv_obj_set_hidden(save, true);
    emp_check(fails_with(screen, EMP_ROLE_BUTTON, "Save",
                         "emp_test_find found no EMP_ROLE_BUTTON with the name \"Save\". Candidates:\n"
                         "  EMP_ROLE_BUTTON \"Save all\" at (10, 20), not visible\n"
                         "  EMP_ROLE_TEXT \"Save\" at (0, 100)\n"),
              "a part of a text does not match, and the log lists the same role and the same name");
    emp_check(fails_with(other, EMP_ROLE_SLIDER, "Volume",
                         "emp_test_find found no EMP_ROLE_SLIDER with the name \"Volume\". Candidates:\n  none\n"),
              "the log says that there is no candidate");
    emp_check(emp_test_find(screen, EMP_ROLE_BUTTON, "Save all") == save, "the test finds a hidden widget");
    lv_obj_clean(screen);
}

static void check_many_matches(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, 200, 100);
    lv_obj_t *second = add_button(box, "Delete", 0, 0);
    (void)add_button(screen, "Delete", 20, 40);
    (void)add_button(screen, "Save", 20, 200);
    emp_check(fails_with(screen, EMP_ROLE_BUTTON, "Delete",
                         "emp_test_find found 2 EMP_ROLE_BUTTON with the name \"Delete\". Use a smaller root. Candidates:\n"
                         "  EMP_ROLE_BUTTON \"Delete\" at (100, 50)\n"
                         "  EMP_ROLE_BUTTON \"Delete\" at (10, 20)\n"),
              "two equal buttons are an error, and the log lists only them");
    emp_check(emp_test_find(box, EMP_ROLE_BUTTON, "Delete") == second, "a smaller root selects one of them");

    for (int32_t i = 0; i < 30; i++) {
        (void)add_button(screen, "Row", 0, 0);
    }
    messages[0] = '\0';
    emp_log_set(keep_message, NULL);
    emp_check(emp_test_find(screen, EMP_ROLE_BUTTON, "Row") == NULL && strstr(messages, "  and 10 more\n") != NULL,
              "the list of the candidates has a limit");
    emp_log_set(NULL, NULL);
    lv_obj_clean(screen);
}

static void check_wrong_arguments(void)
{
    static const char message[] = "emp_test_find needs a root, a role and a name.\n";
    lv_obj_t *screen = emp_test_screen();
    emp_check(fails_with(NULL, EMP_ROLE_BUTTON, "Save", message), "the search needs a root");
    emp_check(fails_with(screen, EMP_ROLE_BUTTON, NULL, message), "the search needs a name");
    emp_check(fails_with(screen, EMP_ROLE_NONE, "", message), "the search needs a role");
    emp_check(fails_with(screen, (emp_role_t)99, "Save", message), "the search needs a correct role");
}

int main(void)
{
    emp_check(fails_with(emp_test_screen(), EMP_ROLE_BUTTON, "Save", "emp_test_find needs a root, a role and a name.\n"),
              "the search needs a running app");
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240, .scale = 2.0f}) == EMP_OK,
              "the test app starts");
    check_one_match();
    check_no_match();
    check_many_matches();
    check_wrong_arguments();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
