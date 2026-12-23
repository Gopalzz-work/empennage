# Styles and Tailwind CSS

The names and values of a style follow Tailwind CSS v4. `src/style/include/empennage/style_fields.inc` lists all fields with their Tailwind utilities. LVGL draws some values differently. This document lists these differences.

| Fields | Difference |
| --- | --- |
| `shadow` | LVGL draws one shadow for each widget. The Tailwind shadows `sm`, `md`, `lg` and `xl` have two layers. Empennage draws only the first layer, which is the larger one. The second layer is small and near the edge, thus a shadow of Empennage is a little lighter there. |
| `shadow` | The blur of LVGL is an approximation of the Gaussian blur of CSS. Its size is equal, or up to 1 pixel smaller. The Vulkan renderer uses the same blur. |
| `text_size`, `leading` | CSS puts one half of the additional line height above each line and one half below it. LVGL puts it only between two lines. Thus a text with one line is as high as its font. |
| `tracking` | LVGL uses whole display pixels. At a small font size, the narrow steps are 0. A child with a different text size uses the factor with its own size. |
| `border_color`, `outline_color` | The default in Tailwind is the text color. The default here is the color of the LVGL theme, or black. Set the color together with the width. |
| `shadow_color` | The color replaces the opacity of the shadow, as in Tailwind. To keep a soft shadow, set the opacity of the color also. |
| `backdrop_blur` | LVGL uses the value as the strength of a fast filter. The result is not equal to a Gaussian blur, and it can be different at the left and the right side. |
| `from`, `to` | LVGL mixes sRGB values. Tailwind mixes in the OKLab color space, thus the middle of a gradient can have a different color. |

## Layout

A size includes the padding and the border, as `box-sizing: border-box` in Tailwind. A reverse row starts at the right, and a reverse column starts at the bottom, as in CSS.

| Fields | Difference |
| --- | --- |
| `w`, `h` | Without a value, a widget has the default size of its LVGL class. It does not fill its parent. Use `EMP_FULL` or `EMP_FIT`. |
| `w`, `h` and their limits | LVGL has only whole percents. Empennage rounds `EMP_FRACTION` down, thus the parts of a row always fit: 1/3 is 33 percent and 1/6 is 16 percent. For exact thirds, use a grid or `grow`. |
| `w`, `h` and their limits | `EMP_FULL` and `EMP_FRACTION` include the margin. In CSS, the margin is outside, and the widget is wider than its parent. |
| `items` | The default is `EMP_START`. The default in Tailwind is stretch, which LVGL does not have for flex. Use `EMP_FULL` for the size of the children. In a grid, `items` has no effect. Use `self` for each child. |
| `content` | The default in Tailwind makes the lines of a wrapped flex higher until they fill the container. LVGL keeps the lines together. With `.items = EMP_CENTER`, the result is equal to CSS. |
| `grow` | It works as `flex-1` of Tailwind: the size of the content does not count, but the minimum size does. Values are whole numbers from 1 to 255. LVGL rounds the size to display pixels. |
| `grow` | LVGL does not subtract the margin of a child that grows. The children are then wider than the row. Use `gap` in place of the margin. |
| flex | The children never become smaller (`shrink`). Use `grow` or a maximum size for a child that must fit. |
| `justify` | If the children are wider than the container, `EMP_BETWEEN`, `EMP_AROUND` and `EMP_EVENLY` put them on top of each other. CSS starts at the first edge. |
| `justify` | A single child of a reverse row with `EMP_BETWEEN` is at the left. In CSS, it is at the right. |
| `flow` | A reverse row or column cannot wrap. |

### Grid

A child without `col_start` and `row_start` gets the next free cell, in the row order of CSS (`grid-auto-flow: row`). A child with only one of the two values also follows the rules of CSS. A grid without `cols` has one column. A grid adds rows for the children that need them, and an added row is as high as its children.

| Fields | Difference |
| --- | --- |
| `justify_self`, `self` | The default is `EMP_START`. In CSS, a child without a size fills its cell. Use `EMP_STRETCH`. |
| `w`, `h` of a child | `EMP_FULL` and `EMP_FRACTION` are parts of the grid, not of the cell. Use `EMP_STRETCH` to fill the cell. |
| `cols`, `rows`, `EMP_FR` | A grid with the size `EMP_FIT` has no free space to share. Each track is then as large as its own content. In CSS, equal tracks stay equal. |
| `EMP_FR` | The number of shares is a whole number from 1 to 99. |
| `EMP_FIT` in a track | In LVGL 9, only children that cover one track count for its size. The track does not grow to fill the container. |
| `col_start`, `col_span` | A grid does not add columns. A child outside the last column moves into it, and a span ends at the last column. If a child has only `row_start` and its row has no free cell, the child covers the last columns of the row. |
| rows | A grid can have 128 rows. All other children go into the last row, and the log has a warning. |

A cell of `lv_obj_set_grid_cell` is stronger than the style. The other children do not use this cell.

## States

- `focus` is `:focus-visible` of CSS. A mouse click on a button does not show it. In a new window, no widget has the focus until the user presses Tab, clicks a widget, or the app calls `lv_group_focus_obj`.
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
- LVGL compares the state before the source of a value. Thus a value of the LVGL theme for a state, such as its outline for the keyboard focus, can be stronger than a base value of Empennage. Set the field in the block of that state also, or call `lv_obj_remove_style_all` before the first style. For the same reason, a local style without a state is weaker than a style that has a block for the active state and sets the same field in any block. Exceptions are the tracks and the cell position of a grid: `lv_obj_set_grid_dsc_array` and the position of `lv_obj_set_grid_cell` are always stronger.
- The children inherit each text field separately. A child can set only `weight` and inherit `text_size`. If the app moves a widget with `lv_obj_set_parent`, the widget and its children keep the old inherited font, line height and letter space until the next style change or display change.
