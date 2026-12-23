# The two renderers

An app looks almost equal with the software renderer of LVGL and with the Vulkan renderer. This document lists the differences that you can see, and what the Vulkan renderer cannot draw. `docs/testing.md` describes how to run a test on both renderers.

## Differences

| Item | Software | Vulkan |
| --- | --- | --- |
| Curved edges | It counts parts of a pixel. An edge pixel at a corner is often a little too light or missing. | The distance from the center of the pixel to the edge gives the opacity. The edge is smoother. The size and the position of the corner are equal. |
| Curved edges, number | | One edge pixel can have a difference of up to 82 from 255, for example at a dark border on a white area. No straight edge changes. |
| Full radius (`EMP_RADIUS_FULL`) | It rounds one half of the short side down. A circle with an odd size has short straight parts. | It uses the exact half. A circle with an odd size is a circle. |
| Shadow of a box with a radius of 2 pixels or more | | Equal size and strength. The difference is 4 from 255 or less, also at the full opacity of the shadow. |
| Shadow of a box with square corners | Its image of a corner is too small for its filter. A shadow with a small blur is up to 15 percent weaker, and a shadow with a blur of 2 pixels is a sharp line. | The same shadow as for a small radius |
| Shadow that is larger than its box | It draws one corner and mirrors it. In the middle, the shadow is a little stronger. | It calculates each pixel from the full box. The difference is 4 from 255 for `EMP_SHADOW_2XL`, and 9 at the full opacity. |
| Text | Always grayscale | Grayscale text has equal glyph images and positions. The difference is 3 from 255 or less. Subpixel text has equal positions. `docs/fonts.md` describes when the renderer uses it. |
| Turned letters | It cuts the smooth edge at the end of a glyph image. | It draws the full edge. One edge pixel can have a large difference. The size and the position are equal. |
| Gradients and transparent colors | It rounds each step down. | It rounds one time. The difference is 3 from 255 or less. |

Straight edges, square boxes, borders, the colors of a gradient at its two ends and the order of all items are equal.

LVGL moves the edge of some shadows by one half of a pixel or one pixel to the inside. This depends on the blur. The Vulkan renderer does the same, because the two shadows must have the same size. LVGL does not blur a shadow with a width of less than 4 pixels, and the Vulkan renderer does not either.

## What Vulkan draws

One shader draws boxes, borders, outlines, gradients and shadows. `src/draw/shaders/box.frag` describes it. Two shaders draw text from the glyph texture: one for grayscale text and one for subpixel text. The Vulkan renderer never uses the CPU to draw. If it does not support a draw task or a value, the item is not visible. A debug build then writes one error for each type of draw task to the log. The number in the message is a value of `lv_draw_task_type_t`.

- **Not complete yet:** images, layers and blur (#25). Layers are necessary for `opacity` and for `clip = EMP_CLIP_ROUNDED`.
- **Not supported:** arcs, lines and triangles of LVGL, gradients that are not horizontal or vertical, and gradients with more than two colors. The styles and components of Empennage do not use them.
- **Text that is not supported:** fonts of LVGL with colored images or outlines. The renderer does not use `scale_x`, `scale_y`, `skew_x` and `skew_y` of `lv_draw_letter`. The software renderer does not use them either.

## The glyph texture

FreeType makes the image of a glyph on the CPU one time. The renderer then copies it into the glyph texture, where all windows use it. Text in a steady frame copies nothing and allocates nothing.

| Limit | Value | Reason |
| --- | --- | --- |
| Size of a page | 2048 x 2048 bytes. A grayscale image has 1 byte for each pixel, and a subpixel image has 3. | A draw command uses one page. A page has 4 million bytes, and 10 fonts with 100 characters and a text size of 40 pixels need approximately 1 million, or 3 million for subpixel text. Thus one page is usually sufficient. |
| Pages | 4 | 16 MB, as the cache of the text module. The renderer makes a page only when it needs one. |
| Images | 8192 | As the cache of the text module |
| New images in one frame | 64 MB | The limit of the GPU module for one frame |

- **Full texture:** the page that the text did not use for the longest time loses all of its images. The renderer makes them again when a text needs them. This also works in the middle of a frame: the GPU keeps the old page until it completed the frame. Thus one frame can draw more glyphs than the texture can contain, but it is slow.
- **Pixel orders:** grayscale text and each pixel order have their own pages. If no window uses an order any more, the renderer releases its pages at the next frame.
- **Large glyphs:** an image that is larger than a page gets a page with its own size. A glyph that is wider than 682 pixels is always grayscale, because its subpixel image does not fit into a page. Some GPUs have no larger textures than 4096 pixels.
- **Fonts of the app:** an app can delete an LVGL font that it made itself, and a new font can have the same address. For such a font, the renderer reads each visible glyph one time in each frame and compares it with the glyph texture. It does not do this for the fonts of Empennage and for fonts with `static_bitmap`, for example the symbols of LVGL.
- **Missing image:** if the renderer cannot make an image, the glyph is not visible, and each such frame writes one error to the log.

## Limits of a frame

A frame can draw 100,000 boxes, borders and shadows. A widget usually needs one to four of them. If a frame has more, the last ones are not visible, and each such frame writes one error to the log, also in a release build. The next frame works again.

The first 13,000 shapes use memory that exists from the start. The first larger frame allocates more memory, and the window keeps it. Thus equal frames allocate nothing.
