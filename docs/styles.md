# Styles and Tailwind CSS

The names and values of a style follow Tailwind CSS v4. `src/style/include/empennage/style_fields.inc` lists all fields with their Tailwind utilities. LVGL draws some values differently. This document lists these differences.

| Fields | Difference |
| --- | --- |
| `shadow` | LVGL draws one shadow for each widget. The Tailwind shadows `sm`, `md`, `lg` and `xl` have two layers. Empennage draws only the first layer, which is the larger one. The second layer is small and near the edge, thus a shadow of Empennage is a little lighter there. |
| `shadow` | The blur of LVGL is an approximation of the Gaussian blur of CSS. Its size is equal. |
| `text_size`, `leading` | CSS puts one half of the additional line height above each line and one half below it. LVGL puts it only between two lines. Thus a text with one line is as high as its font. |
| `tracking` | LVGL uses whole display pixels. At a small font size, the narrow steps are 0. A child with a different text size uses the factor with its own size. |
| `border_color`, `outline_color` | The default in Tailwind is the text color. The default here is the color of the LVGL theme, or black. Set the color together with the width. |
| `shadow_color` | The color replaces the opacity of the shadow, as in Tailwind. To keep a soft shadow, set the opacity of the color also. |
| `backdrop_blur` | LVGL uses the value as the strength of a fast filter. The result is not equal to a Gaussian blur, and it can be different at the left and the right side. |
| `from`, `to` | LVGL mixes sRGB values. Tailwind mixes in the OKLab color space, thus the middle of a gradient can have a different color. |

## States

- `focus` is `:focus-visible` of CSS. A mouse click on a button does not show it.
- LVGL gives the hover state and the pressed state only to the top clickable widget at the pointer. In CSS, the parents also get them. A label is not clickable, thus a button with a label works as in CSS. For other children, call `lv_obj_set_clickable(child, false)`.
- A child without its own text fields inherits the text of the state of its parent. A child that sets a font field, such as `weight`, inherits the other font fields only from the base and width blocks of its parent.

## Colors

Tailwind defines its palette as OKLCH values. Empennage contains the nearest sRGB colors. Some palette colors are outside sRGB, and a monitor with more colors shows them stronger in a browser.

### Hover and pressed colors

`mix` makes a hover or pressed color from each other color. Thus a theme needs only one color for each area:

```c
static const emp_style_t save_button = {
    .bg = EMP_PRIMARY, .text_color = EMP_PRIMARY_FOREGROUND,
    .hover = {.bg = EMP_PRIMARY, .bg.mix = 15},
    .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30},
};
```

- `mix` is the percentage of `EMP_FOREGROUND` in the color. It is `color-mix(in srgb, <color>, <foreground> 15%)` of CSS. The area becomes darker in a light theme and lighter in a dark theme.
- `mix` changes the color first, then `opacity` applies. A transparent color stays transparent.
- Do not use `opacity` for this. The window shows through, and the contrast of white text on `EMP_PRIMARY` then goes below the limit of WCAG AA.
- **Contrast in your own theme:** `mix` moves the area nearer to `foreground`, and the text on the area does not change. The contrast increases only if the text is different from `foreground`: light text on a filled button in a light theme, or dark text in a dark theme. If your theme has a yellow `primary` with dark text in a light theme, each step of `mix` decreases the contrast. Then calculate the contrast for the mixed color, or select a lighter `primary`.

## Order

- A field with the value 0 is not set. `EMP_ZERO` forces 0. For a token, use its value for "nothing", such as `EMP_RADIUS_NONE` or `EMP_TRANSPARENT`.
- A style of Empennage is stronger than the theme of LVGL. A local style, such as from `lv_obj_set_style_pad_top`, is stronger than Empennage. An LVGL style that the app adds after the first Empennage style also stays stronger.
- The order of the blocks is base, `sm`, `md`, `lg`, `hover`, `focus`, `pressed`, `disabled`. It comes before the order of the styles: the `hover` block of an earlier style is stronger than the base block of a later style.
- LVGL compares the state before the source of a value. Thus a value of the LVGL theme for a state, such as its outline for the keyboard focus, can be stronger than a base value of Empennage. Set the field in the block of that state also, or call `lv_obj_remove_style_all` before the first style.
- The children inherit each text field separately. A child can set only `weight` and inherit `text_size`. If the app moves a widget with `lv_obj_set_parent`, the widget and its children keep the old inherited font, line height and letter space until the next style change or display change.
