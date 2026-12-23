/* A wrong value is an error while the program runs. The log names the style and the field, and the widget does not
 * change. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* A plain number in a token field. MSVC accepts it without a warning, thus this test uses it there. GCC and Clang
 * report it. The braces have the same result and give no warning. */
#if defined(_MSC_VER) && !defined(__clang__)
#define PLAIN(member, number) number
#else
#define PLAIN(member, number) {.member = number}
#endif

typedef struct wrong_case {
    const char *field;
    emp_style_t style;
} wrong_case_t;

/* One case for each kind of token and for each place of a color */
static const wrong_case_t plain_numbers[] = {
    {"bg", {.bg = PLAIN(color, 4)}},
    {"from", {.from = PLAIN(color, 4)}},
    {"to", {.to = PLAIN(color, 4)}},
    {"border_color", {.border_color = PLAIN(color, 4)}},
    {"outline_color", {.outline_color = PLAIN(color, 4)}},
    {"shadow_color", {.shadow_color = PLAIN(color, 4)}},
    {"text_color", {.text_color = PLAIN(color, 4)}},
    {"radius", {.radius = PLAIN(radius, 4)}},
    {"shadow", {.shadow = PLAIN(shadow, 4)}},
    {"text_size", {.text_size = PLAIN(text_size, 4)}},
    {"weight", {.weight = PLAIN(weight, 700)}},
    {"leading", {.leading = PLAIN(leading, 4)}},
    {"tracking", {.tracking = PLAIN(tracking, 4)}},
    {"font", {.font = PLAIN(font, 4)}},
    {"backdrop_blur", {.backdrop_blur = PLAIN(blur, 4)}},
};

/* A token in the wrong kind of field, for example through a cast */
static const wrong_case_t other_tokens[] = {
    {"bg", {.bg = {.color = EMP_RADIUS_ID_LG}}},
    {"radius", {.radius = {EMP_SHADOW_ID_MD}}},
    {"radius", {.radius = {EMP_RADIUS_ID_FULL + 1}}},
    {"shadow", {.shadow = {EMP_RADIUS_ID_MD}}},
    {"weight", {.weight = {EMP_WEIGHT_ID_BLACK + 1}}},
};

static const wrong_case_t colors[] = {
    {"bg", {.bg.opacity = 50}},
    {"bg", {.bg = EMP_RED_500, .bg.opacity = 101}},
    {"bg", {.bg.mix = 10}},
    {"bg", {.bg = EMP_PRIMARY, .bg.mix = 101}},
    {"bg", {.bg = EMP_RED_500, .bg.rgb = 0x123456}},
    {"bg", {.bg = EMP_RGB(0x1000000)}},
    {"bg", {.bg = {.color = EMP_PALETTE_RED + 11}}},
};

static const wrong_case_t numbers[] = {
    {"pad", {.pad = -1}},
    {"pad", {.pad = EMP_FULL}},
    {"pad", {.pad = EMP_FR(1)}},
    {"margin", {.margin = EMP_FIT}},
    {"border", {.border = -1}},
    {"opacity", {.opacity = 101}},
    {"opacity", {.opacity = -1}},
    {"w", {.w = EMP_FR(1)}},
    {"w", {.w = -4}},
    {"cols", {.cols = 2.5}},
    {"cols", {.cols = 13}},
    {"col_tracks", {.col_tracks = {1, EMP_FULL}}},
};

static const wrong_case_t keywords[] = {
    {"flow", {.flow = (emp_flow_t)(EMP_GRID + 1)}},
    {"justify", {.justify = EMP_STRETCH}},
    {"items", {.items = EMP_BETWEEN}},
    {"content", {.content = EMP_STRETCH}},
    {"self", {.self = EMP_AROUND}},
    {"border_sides", {.border_sides = (emp_sides_t)(EMP_SIDES_NONE | EMP_SIDE_TOP)}},
    {"decoration", {.decoration = (emp_decoration_t)99}},
    {"decoration", {.decoration = (emp_decoration_t)(EMP_NO_UNDERLINE - 1)}},
    /* A keyword of a different field */
    {"items", {.items = (emp_align_t)EMP_ROW}},
    {"flow", {.flow = (emp_flow_t)EMP_CENTER}},
    {"justify", {.justify = (emp_align_t)EMP_TEXT_CENTER}},
    {"text_align", {.text_align = (emp_text_align_t)EMP_CENTER}},
    {"gradient", {.gradient = (emp_gradient_t)EMP_COLUMN}},
    {"clip", {.clip = (emp_clip_t)EMP_GRADIENT_NONE}},
    {"border_sides", {.border_sides = (emp_sides_t)EMP_ROW}},
    {"transition", {.transition = (emp_transition_t)EMP_EASE_IN}},
    {"ease", {.ease = (emp_ease_t)EMP_TRANSITION_ALL}},
};

static const wrong_case_t blocks[] = {
    {"sm.pad", {.sm = {.pad = -1}}},           {"md.pad", {.md = {.pad = -1}}},
    {"lg.pad", {.lg = {.pad = -1}}},           {"hover.bg", {.hover = {.bg = PLAIN(color, 4)}}},
    {"focus.pad", {.focus = {.pad = -1}}},     {"pressed.pad", {.pressed = {.pad = -1}}},
    {"disabled.pad", {.disabled = {.pad = -1}}},
};

static char last_message[EMP_LOG_MESSAGE_MAX];

static void record(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_ERROR) {
        (void)snprintf(last_message, sizeof(last_message), "%s", message);
    }
}

static void check_case(lv_obj_t *widget, const wrong_case_t *wrong)
{
    emp_style_t style = wrong->style;
    style.name = "save button";
    last_message[0] = '\0';
    const int32_t old_pad = lv_obj_get_style_pad_top(widget, LV_PART_MAIN);

    char field[64];
    (void)snprintf(field, sizeof(field), "field %s.", wrong->field);
    char description[128];
    (void)snprintf(description, sizeof(description), "a wrong value in %s is an error", wrong->field);
    emp_check(emp_style_apply(widget, &style) == EMP_ERROR_INVALID_ARGUMENT, description);
    (void)snprintf(description, sizeof(description), "the log names the style and the field %s", wrong->field);
    emp_check(strstr(last_message, "save button") != NULL && strstr(last_message, field) != NULL, description);
    emp_check(lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == old_pad, "the widget does not change");
}

static void check_all(lv_obj_t *widget, const wrong_case_t *cases, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        check_case(widget, &cases[i]);
    }
}

int main(void)
{
    emp_log_set(record, NULL);
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    emp_check(emp_style_apply(widget, &(emp_style_t){.pad = 3}) == EMP_OK, "a correct style is not an error");
    check_all(widget, plain_numbers, sizeof(plain_numbers) / sizeof(plain_numbers[0]));
    check_all(widget, other_tokens, sizeof(other_tokens) / sizeof(other_tokens[0]));
    check_all(widget, colors, sizeof(colors) / sizeof(colors[0]));
    check_all(widget, numbers, sizeof(numbers) / sizeof(numbers[0]));
    check_all(widget, keywords, sizeof(keywords) / sizeof(keywords[0]));
    check_all(widget, blocks, sizeof(blocks) / sizeof(blocks[0]));
    check_case(widget, &(wrong_case_t){"pad", {.pad = NAN}});
    check_case(widget, &(wrong_case_t){"margin", {.margin = INFINITY}});
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
