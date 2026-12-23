# Tailwind utilities and style fields

This page lists each field of `emp_style_t` with its utility of Tailwind CSS v4. [styles.md](styles.md) describes how to write a style, and where LVGL gives a different result from CSS.

- A **step** is 4 logical pixels, as in Tailwind: `p-4` is `.pad = 4`.
- A number can have a fraction. A field with the value 0 is not set. `EMP_ZERO` forces 0.
- A test compares the tables with `style_fields.inc`.

## Layout of the children

| Field | Tailwind | Values |
| --- | --- | --- |
| `flow` | `flex-row`, `flex-row flex-wrap`, `flex-row-reverse`, `flex-col`, `flex-col flex-wrap`, `flex-col-reverse`, `grid` | `EMP_ROW`, `EMP_ROW_WRAP`, `EMP_ROW_REVERSE`, `EMP_COLUMN`, `EMP_COLUMN_WRAP`, `EMP_COLUMN_REVERSE`, `EMP_GRID`. `EMP_FLOW_NONE` removes the layout. |
| `justify` | `justify-*` | `EMP_START`, `EMP_CENTER`, `EMP_END`, `EMP_BETWEEN`, `EMP_AROUND`, `EMP_EVENLY` |
| `items` | `items-*`, for flex only | `EMP_START`, `EMP_CENTER`, `EMP_END` |
| `content` | `content-*` | The values of `justify` |
| `gap` | `gap-*` | Steps |
| `gap_x` | `gap-x-*` | Steps |
| `gap_y` | `gap-y-*` | Steps |
| `cols` | `grid-cols-<n>` | 1 to 12 |
| `rows` | `grid-rows-<n>` | 1 to 12 |
| `col_tracks` | `grid-cols-[...]` | Up to 12 values: steps, `EMP_FR(n)` or `EMP_FIT` |
| `row_tracks` | `grid-rows-[...]` | As `col_tracks` |

## Place in the parent

| Field | Tailwind | Values |
| --- | --- | --- |
| `grow` | `grow`, `grow-<n>` | 1 to 255 |
| `col_start` | `col-start-<n>` | 1 to 12 |
| `row_start` | `row-start-<n>` | 1 to 12 |
| `col_span` | `col-span-<n>` | 1 to 12 |
| `row_span` | `row-span-<n>` | 1 to 12 |
| `justify_self` | `justify-self-*`, for a grid only | `EMP_START`, `EMP_CENTER`, `EMP_END`, `EMP_STRETCH` |
| `self` | `self-*`, for a grid only | The values of `justify_self` |
| `left` | `left-*`, in a parent without a layout | Steps, also negative |
| `top` | `top-*`, in a parent without a layout | Steps, also negative |
| `translate_x` | `translate-x-*` | Steps, also negative |
| `translate_y` | `translate-y-*` | Steps, also negative |

## Size

All fields accept steps, `EMP_FULL` (`w-full`), `EMP_FRACTION(1, 2)` (`w-1/2`) and `EMP_FIT` (`w-fit`).

**Limit:** LVGL has only whole percents, and `EMP_FRACTION` rounds down. `EMP_FRACTION(1, 3)` is 33 percent and `EMP_FRACTION(1, 6)` is 16 percent, thus six parts of 1/6 leave 4 percent free. For exact parts, use a grid with `cols`, or `grow`.

| Field | Tailwind | Values |
| --- | --- | --- |
| `w` | `w-*` | A size |
| `h` | `h-*` | A size |
| `min_w` | `min-w-*` | A size |
| `min_h` | `min-h-*` | A size |
| `max_w` | `max-w-*` | A size |
| `max_h` | `max-h-*` | A size |

## Space

| Field | Tailwind | Values |
| --- | --- | --- |
| `pad` | `p-*` | Steps |
| `pad_x` | `px-*` | Steps |
| `pad_y` | `py-*` | Steps |
| `pad_t` | `pt-*` | Steps |
| `pad_r` | `pr-*` | Steps |
| `pad_b` | `pb-*` | Steps |
| `pad_l` | `pl-*` | Steps |
| `margin` | `m-*` | Steps, also negative |
| `margin_x` | `mx-*` | Steps, also negative |
| `margin_y` | `my-*` | Steps, also negative |
| `margin_t` | `mt-*` | Steps, also negative |
| `margin_r` | `mr-*` | Steps, also negative |
| `margin_b` | `mb-*` | Steps, also negative |
| `margin_l` | `ml-*` | Steps, also negative |

## Background, border and effects

A **color** is one of these:

- A token of the theme, for example `EMP_PRIMARY`. [themes.md](themes.md) lists the tokens.
- A Tailwind color: `EMP_BLUE_500` is `blue-500`. All 26 families have the shades 50 to 950.
- `EMP_BLACK`, `EMP_WHITE`, `EMP_TRANSPARENT`, or a fixed color such as `EMP_RGB(0x2B7FFF)`.

`bg-blue-500/90` is `.bg = EMP_BLUE_500, .bg.opacity = 90`.

| Field | Tailwind | Values |
| --- | --- | --- |
| `bg` | `bg-<color>` | A color |
| `gradient` | `bg-linear-to-r`, `-l`, `-b`, `-t` | `EMP_GRADIENT_TO_RIGHT`, `EMP_GRADIENT_TO_LEFT`, `EMP_GRADIENT_TO_BOTTOM`, `EMP_GRADIENT_TO_TOP`, `EMP_GRADIENT_NONE` |
| `from` | `from-<color>` | A color |
| `to` | `to-<color>` | A color |
| `radius` | `rounded-*` | `EMP_RADIUS_NONE`, `EMP_RADIUS_XS`, `EMP_RADIUS_SM`, `EMP_RADIUS_MD`, `EMP_RADIUS_LG`, `EMP_RADIUS_XL`, `EMP_RADIUS_2XL`, `EMP_RADIUS_3XL`, `EMP_RADIUS_4XL`, `EMP_RADIUS_FULL` |
| `clip` | `overflow-hidden` | `EMP_CLIP_ROUNDED`, `EMP_CLIP_SQUARE` |
| `border` | `border`, `border-<n>` | Logical pixels |
| `border_sides` | `border-t`, `border-r`, `border-b`, `border-l` | `EMP_SIDE_TOP`, `EMP_SIDE_RIGHT`, `EMP_SIDE_BOTTOM`, `EMP_SIDE_LEFT`, joined with `\|`. Also `EMP_SIDES_ALL` and `EMP_SIDES_NONE`. |
| `border_color` | `border-<color>` | A color |
| `outline` | `outline-<n>` | Logical pixels |
| `outline_offset` | `outline-offset-<n>` | Logical pixels, also negative |
| `outline_color` | `outline-<color>` | A color |
| `shadow` | `shadow-*` | `EMP_SHADOW_NONE`, `EMP_SHADOW_2XS`, `EMP_SHADOW_XS`, `EMP_SHADOW_SM`, `EMP_SHADOW_MD`, `EMP_SHADOW_LG`, `EMP_SHADOW_XL`, `EMP_SHADOW_2XL`. **Limit:** one layer. `shadow-sm` to `shadow-xl` have a second, smaller layer in Tailwind, and Empennage does not draw it. |
| `shadow_color` | `shadow-<color>` | A color |
| `opacity` | `opacity-<n>` | 0 to 100 percent |
| `backdrop_blur` | `backdrop-blur-*` | `EMP_BLUR_NONE`, `EMP_BLUR_XS`, `EMP_BLUR_SM`, `EMP_BLUR_MD`, `EMP_BLUR_LG`, `EMP_BLUR_XL`, `EMP_BLUR_2XL`, `EMP_BLUR_3XL` |

## Text

The children inherit these fields.

| Field | Tailwind | Values |
| --- | --- | --- |
| `font` | `font-sans`, `font-serif`, `font-mono` | `EMP_FONT_SANS`, `EMP_FONT_SERIF`, `EMP_FONT_MONO` |
| `text_size` | `text-xs` to `text-9xl`, with the line height | `EMP_TEXT_XS`, `EMP_TEXT_SM`, `EMP_TEXT_BASE`, `EMP_TEXT_LG`, `EMP_TEXT_XL`, `EMP_TEXT_2XL`, `EMP_TEXT_3XL`, `EMP_TEXT_4XL`, `EMP_TEXT_5XL`, `EMP_TEXT_6XL`, `EMP_TEXT_7XL`, `EMP_TEXT_8XL`, `EMP_TEXT_9XL` |
| `weight` | `font-thin` to `font-black` | `EMP_WEIGHT_THIN`, `EMP_WEIGHT_EXTRALIGHT`, `EMP_WEIGHT_LIGHT`, `EMP_WEIGHT_NORMAL`, `EMP_WEIGHT_MEDIUM`, `EMP_WEIGHT_SEMIBOLD`, `EMP_WEIGHT_BOLD`, `EMP_WEIGHT_EXTRABOLD`, `EMP_WEIGHT_BLACK` |
| `text_color` | `text-<color>` | A color |
| `text_align` | `text-left`, `text-center`, `text-right` | `EMP_TEXT_LEFT`, `EMP_TEXT_CENTER`, `EMP_TEXT_RIGHT` |
| `leading` | `leading-none` to `leading-loose` | `EMP_LEADING_NONE`, `EMP_LEADING_TIGHT`, `EMP_LEADING_SNUG`, `EMP_LEADING_NORMAL`, `EMP_LEADING_RELAXED`, `EMP_LEADING_LOOSE` |
| `tracking` | `tracking-tighter` to `tracking-widest` | `EMP_TRACKING_TIGHTER`, `EMP_TRACKING_TIGHT`, `EMP_TRACKING_NORMAL`, `EMP_TRACKING_WIDE`, `EMP_TRACKING_WIDER`, `EMP_TRACKING_WIDEST` |
| `decoration` | `underline`, `line-through`, `no-underline` | `EMP_UNDERLINE`, `EMP_LINE_THROUGH`, `EMP_NO_UNDERLINE` |

## Transitions

| Field | Tailwind | Values |
| --- | --- | --- |
| `transition` | `transition-colors`, `transition-opacity`, `transition-all`, `transition-none` | `EMP_TRANSITION_COLORS`, `EMP_TRANSITION_OPACITY`, `EMP_TRANSITION_ALL`, `EMP_TRANSITION_NONE` |
| `duration` | `duration-<n>` | Milliseconds. The default is 150. |
| `delay` | `delay-<n>` | Milliseconds |
| `ease` | `ease-linear`, `ease-in`, `ease-out`, `ease-in-out` | `EMP_EASE_LINEAR`, `EMP_EASE_IN`, `EMP_EASE_OUT`, `EMP_EASE_IN_OUT` |

## Variants

| Tailwind | Block of the style |
| --- | --- |
| `sm:`, `md:`, `lg:` | `.sm`, `.md`, `.lg`: the window has 640, 768 or 1024 logical pixels or more |
| `hover:` | `.hover` |
| `focus-visible:` | `.focus` |
| `active:` | `.pressed` |
| `disabled:` | `.disabled` |
| `dark:` | None. Use tokens of the theme, which change with the theme. |

A block cannot contain a second block, thus `md:hover:` does not exist.

## Utilities that are not supported

A style has no field for these utilities. The last column names a function of LVGL or a different way, if there is one. LVGL uses display pixels: see `emp_display_scale`.

| Tailwind | In its place |
| --- | --- |
| `xl:`, `2xl:`, `max-*:`, `group-*:`, `peer-*:`, `first:`, `odd:`, container queries | Apply a different style in the code of the app |
| `hidden`, `invisible` | `lv_obj_set_hidden` |
| `overflow-auto`, `overflow-scroll` | `lv_obj_set_scrollable`, `lv_obj_set_scroll_dir` |
| `overflow-visible` | `lv_obj_set_overflow_visible` |
| `z-*`, `order-*` | `lv_obj_move_to_index` |
| `right-*`, `bottom-*`, `inset-*`, `fixed`, `sticky` | |
| `basis-*`, `shrink-*` | `w` or `h`, and `max_w` or `max_h` |
| `items-stretch`, `items-baseline`, `content-stretch`, `self-*` in a flex | `EMP_FULL` for the size of a child |
| `justify-items-*`, `place-*`, `auto-cols-*`, `auto-rows-*`, `grid-flow-*`, `col-end-*`, `row-end-*` | `justify_self` and `self` of each child, and the span fields |
| `size-*` | `w` and `h` |
| `w-screen`, `min-w-min`, `max-w-prose`, `aspect-*` | |
| `m-auto`, `space-x-*`, `space-y-*`, `divide-*` | `justify`, `gap` |
| `ps-*`, `pe-*`, `ms-*`, `me-*` and all other start and end utilities | The fields for left and right |
| `via-*`, diagonal, radial and conic gradients | |
| `bg-[url(...)]` and the other utilities of background images | `lv_obj_set_style_bg_image_src` |
| `rounded-t-*` and all other utilities for some corners | |
| A different width or color for each side of a border, `border-dashed`, `border-dotted` | |
| `ring-*` | `outline` |
| `inset-shadow-*`, `inset-ring-*`, `text-shadow-*`, `mask-*` | |
| `blur-*`, `brightness-*` and all other filters, except `backdrop-blur-*` | |
| `rotate-*`, `scale-*` | `lv_obj_set_style_transform_rotation`, `lv_obj_set_style_transform_scale` |
| `skew-*`, `perspective-*`, `mix-blend-*` | None. The Vulkan renderer does not draw the skew and the blend modes of LVGL. |
| `truncate`, `line-clamp-*` | `lv_label_set_long_mode` with `LV_LABEL_LONG_MODE_DOTS` |
| `italic`, `uppercase`, `text-justify`, `indent-*`, `whitespace-*`, `break-*`, `hyphens-*`, `list-*`, the color and the style of an underline | |
| `transition-transform`, `transition-shadow` | `EMP_TRANSITION_ALL` |
| `animate-*`, your own `ease-[...]` | `lv_anim_start` of LVGL |
| `cursor-*`, `select-*`, `pointer-events-none` | For the last one: `lv_obj_set_clickable` |

All other utilities that this page does not name are also not supported.
