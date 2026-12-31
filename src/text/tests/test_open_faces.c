/* A fallback font opens only when a text needs it, and the first frame already has the correct letters. */

#include "text_test.h"

#include <emp_internal/text.h>
#include <empennage/font.h>

#include <stdlib.h>

#define MIDDLE "\xE4\xB8\xAD"      /* U+4E2D. Only symbols.otf has it. */
#define UNKNOWN "\xF0\x9F\x9A\x81" /* U+1F681. No font has it. */

static void add_fonts(void)
{
    emp_check(add_font_file("Symbols", "symbols.otf", true) == EMP_OK, "the app adds a fallback font");
    emp_check(add_font_file("Blocks", "blocks-regular.ttf", true) == EMP_OK, "the app adds a second fallback font");
}

static void check_open_faces(void)
{
    start_text_app(300, 100, 1.0f);
    add_fonts();
    const lv_font_t *inter = get_font("Inter", 400, 20);
    (void)add_label("Only Latin text: \xC3\xA9, AV, 0123.", inter, 4, 0);
    emp_check(emp_test_run(100) == EMP_OK, "the app draws Latin text");
    emp_check(emp_text_face_count() == 1U, "Latin text opens only the face of Inter");

    lv_obj_t *label = add_label("A" MIDDLE, inter, 4, 30);
    emp_check(emp_test_run(100) == EMP_OK, "the app draws a character that Inter does not have");
    emp_check(emp_text_face_count() == 2U, "the character opens the face of the first fallback font only");

    lv_label_set_text(label, UNKNOWN);
    emp_check(emp_test_run(100) == EMP_OK, "the app draws a character that no font has");
    emp_check(emp_text_face_count() == 3U, "the unknown character opens all faces");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

/* No face is open that could find the damage later. */
static void check_damaged_fallback(void)
{
    start_text_app(100, 40, 1.0f);
    size_t size = 0;
    uint8_t *data = read_file(font_path("symbols.otf"), &size);
    if (size > 0U) {
        const emp_font_desc_t desc = {.family = "Damaged", .data = data, .size = size / 2U, .fallback = true};
        emp_check(emp_font_add(&desc) == EMP_ERROR_BAD_FORMAT, "a damaged fallback font is an error at once");
    }
    emp_check(emp_text_face_count() == 0U, "the check of a file leaves no open face");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    free(data);
}

/* The golden image comes from the version that opened all faces together with the font. */
static void check_first_frame(void)
{
    start_text_app(180, 100, 1.0f);
    add_fonts();
    (void)add_label("a" MIDDLE "b" UNKNOWN "AV", get_font("Inter", 400, 24), 4, 0);
    (void)add_label("AB" MIDDLE "\xC3\xA9" "BA", get_font("Blocks", 400, 24), 4, 32);
    (void)add_label(MIDDLE MIDDLE " bold", get_font("Inter", 700, 24), 4, 64);
    const uint32_t frames = emp_test_frame_count();
    emp_check_image("first_frame");
    emp_check(emp_test_frame_count() == frames + 1U, "the image is the first frame with the text");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    check_open_faces();
    check_damaged_fallback();
    check_first_frame();
    return emp_check_exit_code();
}
