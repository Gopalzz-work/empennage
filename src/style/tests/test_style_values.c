/* A style is one constant struct. This file is also the proof that each kind of value compiles without a warning. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static const emp_style_t save_button = {
    .flow = EMP_ROW, .gap = 4, .pad = 4, .bg = EMP_BLUE_500,
    .hover = {.bg = EMP_BLUE_600},
};

static const emp_style_t each_kind = {
    .name = "each kind",
    .gap = 1.5,
    .w = EMP_FULL,
    .h = EMP_FRACTION(1, 2),
    .max_w = EMP_FIT,
    .col_tracks = {40, EMP_FR(1), EMP_FIT},
    .bg = EMP_PRIMARY,
    .bg.opacity = 90,
    .text_color = EMP_PRIMARY_FOREGROUND,
    .border_color = EMP_RGB(0x2B7FFF),
    .border_sides = EMP_SIDE_TOP | EMP_SIDE_BOTTOM,
    .radius = EMP_RADIUS_LG,
    .shadow = EMP_SHADOW_MD,
    .text_size = EMP_TEXT_SM,
    .weight = EMP_WEIGHT_SEMIBOLD,
    .leading = EMP_LEADING_TIGHT,
    .tracking = EMP_TRACKING_WIDE,
    .font = EMP_FONT_MONO,
    .backdrop_blur = EMP_BLUR_SM,
    .transition = EMP_TRANSITION_COLORS,
    .duration = 200,
    .ease = EMP_EASE_OUT,
    .sm = {.flow = EMP_COLUMN},
    .md = {.flow = EMP_ROW},
    .lg = {.flow = EMP_GRID, .cols = 3},
    .focus = {.outline = 2, .outline_color = EMP_RING},
    .pressed = {.translate_y = 0.25},
    .disabled = {.opacity = 50},
};

/* A value that forces zero, for each kind of field that has a zero. */
static const emp_style_t zero = {
    .pad = EMP_ZERO,
    .flow = EMP_FLOW_NONE,
    .bg = EMP_TRANSPARENT,
    .radius = EMP_RADIUS_NONE,
    .shadow = EMP_SHADOW_NONE,
    .backdrop_blur = EMP_BLUR_NONE,
    .leading = EMP_LEADING_NONE,
    .tracking = EMP_TRACKING_NORMAL,
    .gradient = EMP_GRADIENT_NONE,
    .clip = EMP_CLIP_SQUARE,
    .border_sides = EMP_SIDES_NONE,
    .decoration = EMP_NO_UNDERLINE,
    .transition = EMP_TRANSITION_NONE,
};

static void check_blocks(void)
{
    emp_check(save_button.gap == 4.0f && save_button.base.gap == 4.0f, "the direct fields are the base block");
    emp_check(save_button.bg.color != save_button.hover.bg.color, "a state block has its own value");
    emp_check(save_button.hover.gap == 0.0f && save_button.focus.flow == EMP_FLOW_UNSET, "other fields are not set");
    emp_check(each_kind.sm.flow == EMP_COLUMN && each_kind.md.flow == EMP_ROW && each_kind.lg.cols == 3.0f,
              "each window width has a block");
    emp_check(each_kind.focus.outline == 2.0f && each_kind.pressed.translate_y == 0.25f &&
                  each_kind.disabled.opacity == 50.0f,
              "each state has a block");
    emp_check(EMP_WIDTH_SM == 640 && EMP_WIDTH_MD == 768 && EMP_WIDTH_LG == 1024, "the widths are those of Tailwind");
}

static void check_numbers(void)
{
    const float half = EMP_FRACTION(1, 2);
    const float numbers[] = {EMP_ZERO, half, EMP_FULL, EMP_FIT, EMP_FR(1), EMP_FR(12)};
    bool all_different = true;
    for (size_t i = 0; i < sizeof(numbers) / sizeof(numbers[0]); i++) {
        for (size_t j = 0; j < i; j++) {
            all_different = all_different && numbers[i] != numbers[j];
        }
    }
    emp_check(all_different, "the special numbers are different");
    emp_check(EMP_FRACTION(1, 3) < half && half < EMP_FRACTION(2, 3), "a fraction keeps its order");
}

static void check_colors(void)
{
    emp_check(each_kind.bg.opacity == 90 && each_kind.bg.color == EMP_COLOR_ID_PRIMARY,
              "the opacity of a color does not remove its token");
    emp_check(each_kind.border_color.color == EMP_COLOR_ID_RGB && each_kind.border_color.rgb == 0x2B7FFF,
              "a fixed color has the same type");

    emp_color_t color = EMP_RED_50;
    emp_check(color.color == EMP_PALETTE_RED, "the first shade is the family");
    color = (emp_color_t)EMP_TAUPE_950;
    emp_check(color.color == EMP_PALETTE_TAUPE + 10, "a color name also works in an expression");
}

static void check_zero(void)
{
    emp_check(zero.pad != 0.0f && zero.flow != EMP_FLOW_UNSET && zero.bg.color != 0 && zero.radius.radius != 0 &&
                  zero.shadow.shadow != 0 && zero.backdrop_blur.blur != 0 && zero.leading.leading != 0 &&
                  zero.tracking.tracking != 0,
              "a forced zero is different from a value that is not set");
    emp_check(zero.gradient != EMP_GRADIENT_UNSET && zero.clip != EMP_CLIP_UNSET &&
                  zero.border_sides != EMP_SIDES_UNSET && zero.decoration != EMP_DECORATION_UNSET &&
                  zero.transition != EMP_TRANSITION_UNSET,
              "a keyword that removes an effect is different from a keyword that is not set");
}

int main(void)
{
    check_blocks();
    check_numbers();
    check_colors();
    check_zero();
    return emp_check_exit_code();
}
