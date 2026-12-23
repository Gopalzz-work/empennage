#include <empennage/style.h>
#include <empennage/theme.h>

/* Each value is set, because all themes use this theme for their missing values. EMP_ZERO is 0.
 * The lengths are the values of Tailwind CSS v4.3. LVGL draws one shadow for each widget, thus a Tailwind shadow with
 * two layers has only its first layer here. */
const emp_theme_t emp_theme_light = {
    .name = "light",
    .tokens = {
        .color = {
            .background = EMP_WHITE,
            .foreground = EMP_ZINC_950,
            .card = EMP_WHITE,
            .card_foreground = EMP_ZINC_950,
            .popover = EMP_WHITE,
            .popover_foreground = EMP_ZINC_950,
            .primary = EMP_BLUE_600,
            .primary_foreground = EMP_WHITE,
            .secondary = EMP_ZINC_200,
            .secondary_foreground = EMP_ZINC_900,
            .muted = EMP_ZINC_100,
            .muted_foreground = EMP_ZINC_600,
            .accent = EMP_ZINC_100,
            .accent_foreground = EMP_ZINC_900,
            .danger = EMP_RED_600,
            .danger_foreground = EMP_WHITE,
            .border = EMP_ZINC_200,
            .input = EMP_ZINC_500,
            .ring = EMP_BLUE_600,
            .selection = EMP_BLUE_200,
            .overlay = EMP_BLACK,
            .overlay.opacity = 50,
        },
        .spacing = 4,
        .radius = {.xs = 2, .sm = 4, .md = 6, .lg = 8, .xl = 12, .xl2 = 16, .xl3 = 24, .xl4 = 32},
        .text = {
            .xs = {.size = 12, .line_height = 16},
            .sm = {.size = 14, .line_height = 20},
            .base = {.size = 16, .line_height = 24},
            .lg = {.size = 18, .line_height = 28},
            .xl = {.size = 20, .line_height = 28},
            .xl2 = {.size = 24, .line_height = 32},
            .xl3 = {.size = 30, .line_height = 36},
            .xl4 = {.size = 36, .line_height = 40},
            .xl5 = {.size = 48, .line_height = 48},
            .xl6 = {.size = 60, .line_height = 60},
            .xl7 = {.size = 72, .line_height = 72},
            .xl8 = {.size = 96, .line_height = 96},
            .xl9 = {.size = 128, .line_height = 128},
        },
        .shadow = {
            .xs2 = {.offset_x = EMP_ZERO, .offset_y = 1, .blur = EMP_ZERO, .spread = EMP_ZERO, .opacity = 5},
            .xs = {.offset_x = EMP_ZERO, .offset_y = 1, .blur = 2, .spread = EMP_ZERO, .opacity = 5},
            .sm = {.offset_x = EMP_ZERO, .offset_y = 1, .blur = 3, .spread = EMP_ZERO, .opacity = 10},
            .md = {.offset_x = EMP_ZERO, .offset_y = 4, .blur = 6, .spread = -1, .opacity = 10},
            .lg = {.offset_x = EMP_ZERO, .offset_y = 10, .blur = 15, .spread = -3, .opacity = 10},
            .xl = {.offset_x = EMP_ZERO, .offset_y = 20, .blur = 25, .spread = -5, .opacity = 10},
            .xl2 = {.offset_x = EMP_ZERO, .offset_y = 25, .blur = 50, .spread = -12, .opacity = 25},
        },
        /* Inter is the only family in the library. An app that needs other families adds them and sets them in its
         * theme. */
        .font = {.sans = "Inter", .serif = "Inter", .mono = "Inter"},
    },
};
