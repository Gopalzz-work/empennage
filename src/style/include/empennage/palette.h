/* The colors of Tailwind CSS v4: 26 families with 11 shades. A theme does not change them. */

#ifndef EMPENNAGE_PALETTE_H
#define EMPENNAGE_PALETTE_H

/* The first shade of each family. The other shades follow in the order of the names below. */
typedef enum emp_palette_family {
    EMP_PALETTE_RED = 0x3000,
    EMP_PALETTE_ORANGE = 0x3010,
    EMP_PALETTE_AMBER = 0x3020,
    EMP_PALETTE_YELLOW = 0x3030,
    EMP_PALETTE_LIME = 0x3040,
    EMP_PALETTE_GREEN = 0x3050,
    EMP_PALETTE_EMERALD = 0x3060,
    EMP_PALETTE_TEAL = 0x3070,
    EMP_PALETTE_CYAN = 0x3080,
    EMP_PALETTE_SKY = 0x3090,
    EMP_PALETTE_BLUE = 0x30A0,
    EMP_PALETTE_INDIGO = 0x30B0,
    EMP_PALETTE_VIOLET = 0x30C0,
    EMP_PALETTE_PURPLE = 0x30D0,
    EMP_PALETTE_FUCHSIA = 0x30E0,
    EMP_PALETTE_PINK = 0x30F0,
    EMP_PALETTE_ROSE = 0x3100,
    EMP_PALETTE_SLATE = 0x3110,
    EMP_PALETTE_GRAY = 0x3120,
    EMP_PALETTE_ZINC = 0x3130,
    EMP_PALETTE_NEUTRAL = 0x3140,
    EMP_PALETTE_STONE = 0x3150,
    EMP_PALETTE_MAUVE = 0x3160,
    EMP_PALETTE_OLIVE = 0x3170,
    EMP_PALETTE_MIST = 0x3180,
    EMP_PALETTE_TAUPE = 0x3190
} emp_palette_family_t;

#define EMP_RED_50 {.color = EMP_PALETTE_RED}
#define EMP_RED_100 {.color = EMP_PALETTE_RED + 1}
#define EMP_RED_200 {.color = EMP_PALETTE_RED + 2}
#define EMP_RED_300 {.color = EMP_PALETTE_RED + 3}
#define EMP_RED_400 {.color = EMP_PALETTE_RED + 4}
#define EMP_RED_500 {.color = EMP_PALETTE_RED + 5}
#define EMP_RED_600 {.color = EMP_PALETTE_RED + 6}
#define EMP_RED_700 {.color = EMP_PALETTE_RED + 7}
#define EMP_RED_800 {.color = EMP_PALETTE_RED + 8}
#define EMP_RED_900 {.color = EMP_PALETTE_RED + 9}
#define EMP_RED_950 {.color = EMP_PALETTE_RED + 10}

#define EMP_ORANGE_50 {.color = EMP_PALETTE_ORANGE}
#define EMP_ORANGE_100 {.color = EMP_PALETTE_ORANGE + 1}
#define EMP_ORANGE_200 {.color = EMP_PALETTE_ORANGE + 2}
#define EMP_ORANGE_300 {.color = EMP_PALETTE_ORANGE + 3}
#define EMP_ORANGE_400 {.color = EMP_PALETTE_ORANGE + 4}
#define EMP_ORANGE_500 {.color = EMP_PALETTE_ORANGE + 5}
#define EMP_ORANGE_600 {.color = EMP_PALETTE_ORANGE + 6}
#define EMP_ORANGE_700 {.color = EMP_PALETTE_ORANGE + 7}
#define EMP_ORANGE_800 {.color = EMP_PALETTE_ORANGE + 8}
#define EMP_ORANGE_900 {.color = EMP_PALETTE_ORANGE + 9}
#define EMP_ORANGE_950 {.color = EMP_PALETTE_ORANGE + 10}

#define EMP_AMBER_50 {.color = EMP_PALETTE_AMBER}
#define EMP_AMBER_100 {.color = EMP_PALETTE_AMBER + 1}
#define EMP_AMBER_200 {.color = EMP_PALETTE_AMBER + 2}
#define EMP_AMBER_300 {.color = EMP_PALETTE_AMBER + 3}
#define EMP_AMBER_400 {.color = EMP_PALETTE_AMBER + 4}
#define EMP_AMBER_500 {.color = EMP_PALETTE_AMBER + 5}
#define EMP_AMBER_600 {.color = EMP_PALETTE_AMBER + 6}
#define EMP_AMBER_700 {.color = EMP_PALETTE_AMBER + 7}
#define EMP_AMBER_800 {.color = EMP_PALETTE_AMBER + 8}
#define EMP_AMBER_900 {.color = EMP_PALETTE_AMBER + 9}
#define EMP_AMBER_950 {.color = EMP_PALETTE_AMBER + 10}

#define EMP_YELLOW_50 {.color = EMP_PALETTE_YELLOW}
#define EMP_YELLOW_100 {.color = EMP_PALETTE_YELLOW + 1}
#define EMP_YELLOW_200 {.color = EMP_PALETTE_YELLOW + 2}
#define EMP_YELLOW_300 {.color = EMP_PALETTE_YELLOW + 3}
#define EMP_YELLOW_400 {.color = EMP_PALETTE_YELLOW + 4}
#define EMP_YELLOW_500 {.color = EMP_PALETTE_YELLOW + 5}
#define EMP_YELLOW_600 {.color = EMP_PALETTE_YELLOW + 6}
#define EMP_YELLOW_700 {.color = EMP_PALETTE_YELLOW + 7}
#define EMP_YELLOW_800 {.color = EMP_PALETTE_YELLOW + 8}
#define EMP_YELLOW_900 {.color = EMP_PALETTE_YELLOW + 9}
#define EMP_YELLOW_950 {.color = EMP_PALETTE_YELLOW + 10}

#define EMP_LIME_50 {.color = EMP_PALETTE_LIME}
#define EMP_LIME_100 {.color = EMP_PALETTE_LIME + 1}
#define EMP_LIME_200 {.color = EMP_PALETTE_LIME + 2}
#define EMP_LIME_300 {.color = EMP_PALETTE_LIME + 3}
#define EMP_LIME_400 {.color = EMP_PALETTE_LIME + 4}
#define EMP_LIME_500 {.color = EMP_PALETTE_LIME + 5}
#define EMP_LIME_600 {.color = EMP_PALETTE_LIME + 6}
#define EMP_LIME_700 {.color = EMP_PALETTE_LIME + 7}
#define EMP_LIME_800 {.color = EMP_PALETTE_LIME + 8}
#define EMP_LIME_900 {.color = EMP_PALETTE_LIME + 9}
#define EMP_LIME_950 {.color = EMP_PALETTE_LIME + 10}

#define EMP_GREEN_50 {.color = EMP_PALETTE_GREEN}
#define EMP_GREEN_100 {.color = EMP_PALETTE_GREEN + 1}
#define EMP_GREEN_200 {.color = EMP_PALETTE_GREEN + 2}
#define EMP_GREEN_300 {.color = EMP_PALETTE_GREEN + 3}
#define EMP_GREEN_400 {.color = EMP_PALETTE_GREEN + 4}
#define EMP_GREEN_500 {.color = EMP_PALETTE_GREEN + 5}
#define EMP_GREEN_600 {.color = EMP_PALETTE_GREEN + 6}
#define EMP_GREEN_700 {.color = EMP_PALETTE_GREEN + 7}
#define EMP_GREEN_800 {.color = EMP_PALETTE_GREEN + 8}
#define EMP_GREEN_900 {.color = EMP_PALETTE_GREEN + 9}
#define EMP_GREEN_950 {.color = EMP_PALETTE_GREEN + 10}

#define EMP_EMERALD_50 {.color = EMP_PALETTE_EMERALD}
#define EMP_EMERALD_100 {.color = EMP_PALETTE_EMERALD + 1}
#define EMP_EMERALD_200 {.color = EMP_PALETTE_EMERALD + 2}
#define EMP_EMERALD_300 {.color = EMP_PALETTE_EMERALD + 3}
#define EMP_EMERALD_400 {.color = EMP_PALETTE_EMERALD + 4}
#define EMP_EMERALD_500 {.color = EMP_PALETTE_EMERALD + 5}
#define EMP_EMERALD_600 {.color = EMP_PALETTE_EMERALD + 6}
#define EMP_EMERALD_700 {.color = EMP_PALETTE_EMERALD + 7}
#define EMP_EMERALD_800 {.color = EMP_PALETTE_EMERALD + 8}
#define EMP_EMERALD_900 {.color = EMP_PALETTE_EMERALD + 9}
#define EMP_EMERALD_950 {.color = EMP_PALETTE_EMERALD + 10}

#define EMP_TEAL_50 {.color = EMP_PALETTE_TEAL}
#define EMP_TEAL_100 {.color = EMP_PALETTE_TEAL + 1}
#define EMP_TEAL_200 {.color = EMP_PALETTE_TEAL + 2}
#define EMP_TEAL_300 {.color = EMP_PALETTE_TEAL + 3}
#define EMP_TEAL_400 {.color = EMP_PALETTE_TEAL + 4}
#define EMP_TEAL_500 {.color = EMP_PALETTE_TEAL + 5}
#define EMP_TEAL_600 {.color = EMP_PALETTE_TEAL + 6}
#define EMP_TEAL_700 {.color = EMP_PALETTE_TEAL + 7}
#define EMP_TEAL_800 {.color = EMP_PALETTE_TEAL + 8}
#define EMP_TEAL_900 {.color = EMP_PALETTE_TEAL + 9}
#define EMP_TEAL_950 {.color = EMP_PALETTE_TEAL + 10}

#define EMP_CYAN_50 {.color = EMP_PALETTE_CYAN}
#define EMP_CYAN_100 {.color = EMP_PALETTE_CYAN + 1}
#define EMP_CYAN_200 {.color = EMP_PALETTE_CYAN + 2}
#define EMP_CYAN_300 {.color = EMP_PALETTE_CYAN + 3}
#define EMP_CYAN_400 {.color = EMP_PALETTE_CYAN + 4}
#define EMP_CYAN_500 {.color = EMP_PALETTE_CYAN + 5}
#define EMP_CYAN_600 {.color = EMP_PALETTE_CYAN + 6}
#define EMP_CYAN_700 {.color = EMP_PALETTE_CYAN + 7}
#define EMP_CYAN_800 {.color = EMP_PALETTE_CYAN + 8}
#define EMP_CYAN_900 {.color = EMP_PALETTE_CYAN + 9}
#define EMP_CYAN_950 {.color = EMP_PALETTE_CYAN + 10}

#define EMP_SKY_50 {.color = EMP_PALETTE_SKY}
#define EMP_SKY_100 {.color = EMP_PALETTE_SKY + 1}
#define EMP_SKY_200 {.color = EMP_PALETTE_SKY + 2}
#define EMP_SKY_300 {.color = EMP_PALETTE_SKY + 3}
#define EMP_SKY_400 {.color = EMP_PALETTE_SKY + 4}
#define EMP_SKY_500 {.color = EMP_PALETTE_SKY + 5}
#define EMP_SKY_600 {.color = EMP_PALETTE_SKY + 6}
#define EMP_SKY_700 {.color = EMP_PALETTE_SKY + 7}
#define EMP_SKY_800 {.color = EMP_PALETTE_SKY + 8}
#define EMP_SKY_900 {.color = EMP_PALETTE_SKY + 9}
#define EMP_SKY_950 {.color = EMP_PALETTE_SKY + 10}

#define EMP_BLUE_50 {.color = EMP_PALETTE_BLUE}
#define EMP_BLUE_100 {.color = EMP_PALETTE_BLUE + 1}
#define EMP_BLUE_200 {.color = EMP_PALETTE_BLUE + 2}
#define EMP_BLUE_300 {.color = EMP_PALETTE_BLUE + 3}
#define EMP_BLUE_400 {.color = EMP_PALETTE_BLUE + 4}
#define EMP_BLUE_500 {.color = EMP_PALETTE_BLUE + 5}
#define EMP_BLUE_600 {.color = EMP_PALETTE_BLUE + 6}
#define EMP_BLUE_700 {.color = EMP_PALETTE_BLUE + 7}
#define EMP_BLUE_800 {.color = EMP_PALETTE_BLUE + 8}
#define EMP_BLUE_900 {.color = EMP_PALETTE_BLUE + 9}
#define EMP_BLUE_950 {.color = EMP_PALETTE_BLUE + 10}

#define EMP_INDIGO_50 {.color = EMP_PALETTE_INDIGO}
#define EMP_INDIGO_100 {.color = EMP_PALETTE_INDIGO + 1}
#define EMP_INDIGO_200 {.color = EMP_PALETTE_INDIGO + 2}
#define EMP_INDIGO_300 {.color = EMP_PALETTE_INDIGO + 3}
#define EMP_INDIGO_400 {.color = EMP_PALETTE_INDIGO + 4}
#define EMP_INDIGO_500 {.color = EMP_PALETTE_INDIGO + 5}
#define EMP_INDIGO_600 {.color = EMP_PALETTE_INDIGO + 6}
#define EMP_INDIGO_700 {.color = EMP_PALETTE_INDIGO + 7}
#define EMP_INDIGO_800 {.color = EMP_PALETTE_INDIGO + 8}
#define EMP_INDIGO_900 {.color = EMP_PALETTE_INDIGO + 9}
#define EMP_INDIGO_950 {.color = EMP_PALETTE_INDIGO + 10}

#define EMP_VIOLET_50 {.color = EMP_PALETTE_VIOLET}
#define EMP_VIOLET_100 {.color = EMP_PALETTE_VIOLET + 1}
#define EMP_VIOLET_200 {.color = EMP_PALETTE_VIOLET + 2}
#define EMP_VIOLET_300 {.color = EMP_PALETTE_VIOLET + 3}
#define EMP_VIOLET_400 {.color = EMP_PALETTE_VIOLET + 4}
#define EMP_VIOLET_500 {.color = EMP_PALETTE_VIOLET + 5}
#define EMP_VIOLET_600 {.color = EMP_PALETTE_VIOLET + 6}
#define EMP_VIOLET_700 {.color = EMP_PALETTE_VIOLET + 7}
#define EMP_VIOLET_800 {.color = EMP_PALETTE_VIOLET + 8}
#define EMP_VIOLET_900 {.color = EMP_PALETTE_VIOLET + 9}
#define EMP_VIOLET_950 {.color = EMP_PALETTE_VIOLET + 10}

#define EMP_PURPLE_50 {.color = EMP_PALETTE_PURPLE}
#define EMP_PURPLE_100 {.color = EMP_PALETTE_PURPLE + 1}
#define EMP_PURPLE_200 {.color = EMP_PALETTE_PURPLE + 2}
#define EMP_PURPLE_300 {.color = EMP_PALETTE_PURPLE + 3}
#define EMP_PURPLE_400 {.color = EMP_PALETTE_PURPLE + 4}
#define EMP_PURPLE_500 {.color = EMP_PALETTE_PURPLE + 5}
#define EMP_PURPLE_600 {.color = EMP_PALETTE_PURPLE + 6}
#define EMP_PURPLE_700 {.color = EMP_PALETTE_PURPLE + 7}
#define EMP_PURPLE_800 {.color = EMP_PALETTE_PURPLE + 8}
#define EMP_PURPLE_900 {.color = EMP_PALETTE_PURPLE + 9}
#define EMP_PURPLE_950 {.color = EMP_PALETTE_PURPLE + 10}

#define EMP_FUCHSIA_50 {.color = EMP_PALETTE_FUCHSIA}
#define EMP_FUCHSIA_100 {.color = EMP_PALETTE_FUCHSIA + 1}
#define EMP_FUCHSIA_200 {.color = EMP_PALETTE_FUCHSIA + 2}
#define EMP_FUCHSIA_300 {.color = EMP_PALETTE_FUCHSIA + 3}
#define EMP_FUCHSIA_400 {.color = EMP_PALETTE_FUCHSIA + 4}
#define EMP_FUCHSIA_500 {.color = EMP_PALETTE_FUCHSIA + 5}
#define EMP_FUCHSIA_600 {.color = EMP_PALETTE_FUCHSIA + 6}
#define EMP_FUCHSIA_700 {.color = EMP_PALETTE_FUCHSIA + 7}
#define EMP_FUCHSIA_800 {.color = EMP_PALETTE_FUCHSIA + 8}
#define EMP_FUCHSIA_900 {.color = EMP_PALETTE_FUCHSIA + 9}
#define EMP_FUCHSIA_950 {.color = EMP_PALETTE_FUCHSIA + 10}

#define EMP_PINK_50 {.color = EMP_PALETTE_PINK}
#define EMP_PINK_100 {.color = EMP_PALETTE_PINK + 1}
#define EMP_PINK_200 {.color = EMP_PALETTE_PINK + 2}
#define EMP_PINK_300 {.color = EMP_PALETTE_PINK + 3}
#define EMP_PINK_400 {.color = EMP_PALETTE_PINK + 4}
#define EMP_PINK_500 {.color = EMP_PALETTE_PINK + 5}
#define EMP_PINK_600 {.color = EMP_PALETTE_PINK + 6}
#define EMP_PINK_700 {.color = EMP_PALETTE_PINK + 7}
#define EMP_PINK_800 {.color = EMP_PALETTE_PINK + 8}
#define EMP_PINK_900 {.color = EMP_PALETTE_PINK + 9}
#define EMP_PINK_950 {.color = EMP_PALETTE_PINK + 10}

#define EMP_ROSE_50 {.color = EMP_PALETTE_ROSE}
#define EMP_ROSE_100 {.color = EMP_PALETTE_ROSE + 1}
#define EMP_ROSE_200 {.color = EMP_PALETTE_ROSE + 2}
#define EMP_ROSE_300 {.color = EMP_PALETTE_ROSE + 3}
#define EMP_ROSE_400 {.color = EMP_PALETTE_ROSE + 4}
#define EMP_ROSE_500 {.color = EMP_PALETTE_ROSE + 5}
#define EMP_ROSE_600 {.color = EMP_PALETTE_ROSE + 6}
#define EMP_ROSE_700 {.color = EMP_PALETTE_ROSE + 7}
#define EMP_ROSE_800 {.color = EMP_PALETTE_ROSE + 8}
#define EMP_ROSE_900 {.color = EMP_PALETTE_ROSE + 9}
#define EMP_ROSE_950 {.color = EMP_PALETTE_ROSE + 10}

#define EMP_SLATE_50 {.color = EMP_PALETTE_SLATE}
#define EMP_SLATE_100 {.color = EMP_PALETTE_SLATE + 1}
#define EMP_SLATE_200 {.color = EMP_PALETTE_SLATE + 2}
#define EMP_SLATE_300 {.color = EMP_PALETTE_SLATE + 3}
#define EMP_SLATE_400 {.color = EMP_PALETTE_SLATE + 4}
#define EMP_SLATE_500 {.color = EMP_PALETTE_SLATE + 5}
#define EMP_SLATE_600 {.color = EMP_PALETTE_SLATE + 6}
#define EMP_SLATE_700 {.color = EMP_PALETTE_SLATE + 7}
#define EMP_SLATE_800 {.color = EMP_PALETTE_SLATE + 8}
#define EMP_SLATE_900 {.color = EMP_PALETTE_SLATE + 9}
#define EMP_SLATE_950 {.color = EMP_PALETTE_SLATE + 10}

#define EMP_GRAY_50 {.color = EMP_PALETTE_GRAY}
#define EMP_GRAY_100 {.color = EMP_PALETTE_GRAY + 1}
#define EMP_GRAY_200 {.color = EMP_PALETTE_GRAY + 2}
#define EMP_GRAY_300 {.color = EMP_PALETTE_GRAY + 3}
#define EMP_GRAY_400 {.color = EMP_PALETTE_GRAY + 4}
#define EMP_GRAY_500 {.color = EMP_PALETTE_GRAY + 5}
#define EMP_GRAY_600 {.color = EMP_PALETTE_GRAY + 6}
#define EMP_GRAY_700 {.color = EMP_PALETTE_GRAY + 7}
#define EMP_GRAY_800 {.color = EMP_PALETTE_GRAY + 8}
#define EMP_GRAY_900 {.color = EMP_PALETTE_GRAY + 9}
#define EMP_GRAY_950 {.color = EMP_PALETTE_GRAY + 10}

#define EMP_ZINC_50 {.color = EMP_PALETTE_ZINC}
#define EMP_ZINC_100 {.color = EMP_PALETTE_ZINC + 1}
#define EMP_ZINC_200 {.color = EMP_PALETTE_ZINC + 2}
#define EMP_ZINC_300 {.color = EMP_PALETTE_ZINC + 3}
#define EMP_ZINC_400 {.color = EMP_PALETTE_ZINC + 4}
#define EMP_ZINC_500 {.color = EMP_PALETTE_ZINC + 5}
#define EMP_ZINC_600 {.color = EMP_PALETTE_ZINC + 6}
#define EMP_ZINC_700 {.color = EMP_PALETTE_ZINC + 7}
#define EMP_ZINC_800 {.color = EMP_PALETTE_ZINC + 8}
#define EMP_ZINC_900 {.color = EMP_PALETTE_ZINC + 9}
#define EMP_ZINC_950 {.color = EMP_PALETTE_ZINC + 10}

#define EMP_NEUTRAL_50 {.color = EMP_PALETTE_NEUTRAL}
#define EMP_NEUTRAL_100 {.color = EMP_PALETTE_NEUTRAL + 1}
#define EMP_NEUTRAL_200 {.color = EMP_PALETTE_NEUTRAL + 2}
#define EMP_NEUTRAL_300 {.color = EMP_PALETTE_NEUTRAL + 3}
#define EMP_NEUTRAL_400 {.color = EMP_PALETTE_NEUTRAL + 4}
#define EMP_NEUTRAL_500 {.color = EMP_PALETTE_NEUTRAL + 5}
#define EMP_NEUTRAL_600 {.color = EMP_PALETTE_NEUTRAL + 6}
#define EMP_NEUTRAL_700 {.color = EMP_PALETTE_NEUTRAL + 7}
#define EMP_NEUTRAL_800 {.color = EMP_PALETTE_NEUTRAL + 8}
#define EMP_NEUTRAL_900 {.color = EMP_PALETTE_NEUTRAL + 9}
#define EMP_NEUTRAL_950 {.color = EMP_PALETTE_NEUTRAL + 10}

#define EMP_STONE_50 {.color = EMP_PALETTE_STONE}
#define EMP_STONE_100 {.color = EMP_PALETTE_STONE + 1}
#define EMP_STONE_200 {.color = EMP_PALETTE_STONE + 2}
#define EMP_STONE_300 {.color = EMP_PALETTE_STONE + 3}
#define EMP_STONE_400 {.color = EMP_PALETTE_STONE + 4}
#define EMP_STONE_500 {.color = EMP_PALETTE_STONE + 5}
#define EMP_STONE_600 {.color = EMP_PALETTE_STONE + 6}
#define EMP_STONE_700 {.color = EMP_PALETTE_STONE + 7}
#define EMP_STONE_800 {.color = EMP_PALETTE_STONE + 8}
#define EMP_STONE_900 {.color = EMP_PALETTE_STONE + 9}
#define EMP_STONE_950 {.color = EMP_PALETTE_STONE + 10}

#define EMP_MAUVE_50 {.color = EMP_PALETTE_MAUVE}
#define EMP_MAUVE_100 {.color = EMP_PALETTE_MAUVE + 1}
#define EMP_MAUVE_200 {.color = EMP_PALETTE_MAUVE + 2}
#define EMP_MAUVE_300 {.color = EMP_PALETTE_MAUVE + 3}
#define EMP_MAUVE_400 {.color = EMP_PALETTE_MAUVE + 4}
#define EMP_MAUVE_500 {.color = EMP_PALETTE_MAUVE + 5}
#define EMP_MAUVE_600 {.color = EMP_PALETTE_MAUVE + 6}
#define EMP_MAUVE_700 {.color = EMP_PALETTE_MAUVE + 7}
#define EMP_MAUVE_800 {.color = EMP_PALETTE_MAUVE + 8}
#define EMP_MAUVE_900 {.color = EMP_PALETTE_MAUVE + 9}
#define EMP_MAUVE_950 {.color = EMP_PALETTE_MAUVE + 10}

#define EMP_OLIVE_50 {.color = EMP_PALETTE_OLIVE}
#define EMP_OLIVE_100 {.color = EMP_PALETTE_OLIVE + 1}
#define EMP_OLIVE_200 {.color = EMP_PALETTE_OLIVE + 2}
#define EMP_OLIVE_300 {.color = EMP_PALETTE_OLIVE + 3}
#define EMP_OLIVE_400 {.color = EMP_PALETTE_OLIVE + 4}
#define EMP_OLIVE_500 {.color = EMP_PALETTE_OLIVE + 5}
#define EMP_OLIVE_600 {.color = EMP_PALETTE_OLIVE + 6}
#define EMP_OLIVE_700 {.color = EMP_PALETTE_OLIVE + 7}
#define EMP_OLIVE_800 {.color = EMP_PALETTE_OLIVE + 8}
#define EMP_OLIVE_900 {.color = EMP_PALETTE_OLIVE + 9}
#define EMP_OLIVE_950 {.color = EMP_PALETTE_OLIVE + 10}

#define EMP_MIST_50 {.color = EMP_PALETTE_MIST}
#define EMP_MIST_100 {.color = EMP_PALETTE_MIST + 1}
#define EMP_MIST_200 {.color = EMP_PALETTE_MIST + 2}
#define EMP_MIST_300 {.color = EMP_PALETTE_MIST + 3}
#define EMP_MIST_400 {.color = EMP_PALETTE_MIST + 4}
#define EMP_MIST_500 {.color = EMP_PALETTE_MIST + 5}
#define EMP_MIST_600 {.color = EMP_PALETTE_MIST + 6}
#define EMP_MIST_700 {.color = EMP_PALETTE_MIST + 7}
#define EMP_MIST_800 {.color = EMP_PALETTE_MIST + 8}
#define EMP_MIST_900 {.color = EMP_PALETTE_MIST + 9}
#define EMP_MIST_950 {.color = EMP_PALETTE_MIST + 10}

#define EMP_TAUPE_50 {.color = EMP_PALETTE_TAUPE}
#define EMP_TAUPE_100 {.color = EMP_PALETTE_TAUPE + 1}
#define EMP_TAUPE_200 {.color = EMP_PALETTE_TAUPE + 2}
#define EMP_TAUPE_300 {.color = EMP_PALETTE_TAUPE + 3}
#define EMP_TAUPE_400 {.color = EMP_PALETTE_TAUPE + 4}
#define EMP_TAUPE_500 {.color = EMP_PALETTE_TAUPE + 5}
#define EMP_TAUPE_600 {.color = EMP_PALETTE_TAUPE + 6}
#define EMP_TAUPE_700 {.color = EMP_PALETTE_TAUPE + 7}
#define EMP_TAUPE_800 {.color = EMP_PALETTE_TAUPE + 8}
#define EMP_TAUPE_900 {.color = EMP_PALETTE_TAUPE + 9}
#define EMP_TAUPE_950 {.color = EMP_PALETTE_TAUPE + 10}

#endif
