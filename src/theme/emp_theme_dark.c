#include <empennage/theme.h>

/* The other values come from emp_theme_light. */
const emp_theme_t emp_theme_dark = {
    .name = "dark",
    .base = &emp_theme_light,
    .tokens = {
        .color = {
            .background = EMP_ZINC_950,
            .foreground = EMP_ZINC_50,
            .card = EMP_ZINC_900,
            .card_foreground = EMP_ZINC_50,
            .popover = EMP_ZINC_900,
            .popover_foreground = EMP_ZINC_50,
            .primary = EMP_BLUE_500,
            .primary_foreground = EMP_ZINC_950,
            .secondary = EMP_ZINC_800,
            .secondary_foreground = EMP_ZINC_50,
            .muted = EMP_ZINC_800,
            .muted_foreground = EMP_ZINC_400,
            .accent = EMP_ZINC_800,
            .accent_foreground = EMP_ZINC_50,
            .danger = EMP_RED_500,
            .danger_foreground = EMP_ZINC_950,
            .border = EMP_ZINC_800,
            .input = EMP_ZINC_500,
            .ring = EMP_BLUE_500,
            .selection = EMP_BLUE_800,
            .overlay = EMP_BLACK,
            .overlay.opacity = 50,
        },
    },
};
