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

## Colors

Tailwind defines its palette as OKLCH values. Empennage contains the nearest sRGB colors. Some palette colors are outside sRGB, and a monitor with more colors shows them stronger in a browser.

## Order

- A field with the value 0 is not set. `EMP_ZERO` forces 0. For a token, use its value for "nothing", such as `EMP_RADIUS_NONE` or `EMP_TRANSPARENT`.
- A style of Empennage is stronger than the theme of LVGL. A local style, such as from `lv_obj_set_style_pad_top`, is stronger than Empennage. An LVGL style that the app adds after the first Empennage style also stays stronger.
- The children inherit each text field separately. A child can set only `weight` and inherit `text_size`. If the app moves a widget with `lv_obj_set_parent`, the widget and its children keep the old inherited font, line height and letter space until the next style change or display change.
