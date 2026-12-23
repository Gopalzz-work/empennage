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
| Gradients and transparent colors | It rounds each step down. | It rounds one time. The difference is 3 from 255 or less. |

Straight edges, square boxes, borders, the colors of a gradient at its two ends and the order of all items are equal.

LVGL moves the edge of some shadows by one half of a pixel or one pixel to the inside. This depends on the blur. The Vulkan renderer does the same, because the two shadows must have the same size. LVGL does not blur a shadow with a width of less than 4 pixels, and the Vulkan renderer does not either.

## What Vulkan draws

One shader draws boxes, borders, outlines, gradients and shadows. `src/draw/shaders/box.frag` describes it. The Vulkan renderer never uses the CPU to draw. If it does not support a draw task or a value, the item is not visible. A debug build then writes one error for each type of draw task to the log. The number in the message is a value of `lv_draw_task_type_t`.

- **Not complete yet:** text (#27, #28), images, layers and blur (#25). Layers are necessary for `opacity` and for `clip = EMP_CLIP_ROUNDED`.
- **Not supported:** arcs, lines and triangles of LVGL, gradients that are not horizontal or vertical, and gradients with more than two colors. The styles and components of Empennage do not use them.

## Windows

The Vulkan renderer keeps one image for each window and draws only the changed areas into it. The window shows a copy of this image. `src/gpu/emp_gpu_window.c` describes the method.

- **Colors:** the window gets a format with 8 bits for each color and without a conversion of the colors (`VK_FORMAT_B8G8R8A8_UNORM` or `VK_FORMAT_R8G8B8A8_UNORM` with `VK_COLOR_SPACE_SRGB_NONLINEAR_KHR`). Thus each pixel of the window is equal to the pixel in the golden image.
- **Copy:** Vulkan does not guarantee that a program can copy to the images of a window. All known desktop drivers permit it. If the GPU does not permit it, or if the window has no such format, `emp_window_open` returns `EMP_ERROR_NOT_SUPPORTED`, and the log contains the reason. There is no second method that draws the copy with a shader.
- **Present mode:** `present_mode` of `emp_window_desc_t` selects it. If the system does not have the mode, the window uses `EMP_PRESENT_VSYNC`, and the log contains one warning.

| `emp_present_mode_t` | Vulkan |
| --- | --- |
| `EMP_PRESENT_VSYNC` | `VK_PRESENT_MODE_FIFO_KHR` |
| `EMP_PRESENT_LATEST` | `VK_PRESENT_MODE_MAILBOX_KHR` |
| `EMP_PRESENT_IMMEDIATE` | `VK_PRESENT_MODE_IMMEDIATE_KHR` |

- **Minimized and hidden windows** show nothing. The app does not wait for them, and it submits a frame only if its UI changes. Some systems do not tell the app that a window is hidden, but only give no image to it. The app then waits 100 ms one time. After that, it tries again each 250 ms without a wait, until the window is visible.

## Limits of a frame

A frame can draw 100,000 boxes, borders and shadows. A widget usually needs one to four of them. If a frame has more, the last ones are not visible, and each such frame writes one error to the log, also in a release build. The next frame works again.

The first 13,000 shapes use memory that exists from the start. The first larger frame allocates more memory, and the window keeps it. Thus equal frames allocate nothing.
