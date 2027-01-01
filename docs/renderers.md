# The two renderers

An app looks almost equal with the software renderer of LVGL and with the Vulkan renderer. This document describes which renderer an app gets, the differences that you can see, what the Vulkan renderer cannot draw, and what occurs after a reset of the GPU driver. `docs/testing.md` describes how to run a test on both renderers.

## Which renderer for which app

Vulkan is the default. Empennage cannot know at the start how large an app becomes, thus the developer of a small app selects the software renderer.

| App | `renderer` of `emp_config_t` | Reason |
| --- | --- | --- |
| Small tool: a small window with some components and little motion | `EMP_RENDERER_SOFTWARE` | A window with one button uses 8 MB of private memory on Windows, and 100 MB with Vulkan. The text is grayscale. |
| Usual app: a large window, more windows, or text that the user reads for a long time | `EMP_RENDERER_AUTO`, the default | The text can be subpixel text, and the GPU draws large areas. Without a usable GPU, the software renderer draws the UI. |
| App with much motion or many pictures: animations, gauges, blur, images with a scale or a rotation | `EMP_RENDERER_AUTO`, the default | The software renderer uses the CPU for each changed pixel. Full frames at 62 Hz in a window of 1920 x 1080 use 374 ms of CPU time in one second. Lines and arcs move smoothly only with Vulkan. |

This line selects the software renderer:

<!-- code: part of examples/fetch_content/main.c -->
```c
    emp_result_t result = emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE});
```

- An app that always uses the software renderer can also leave Vulkan out of the program. See "A build with one renderer".
- `docs/benchmark.md` has the memory after each step of the start, and the limits that CI checks. The conditions of the CPU time are below the next table of measurements.

## Selection of the renderer

The app selects the renderer with `renderer` of `emp_config_t`.

| `emp_renderer_t` | Renderer | If Vulkan is not available |
| --- | --- | --- |
| `EMP_RENDERER_AUTO`, the default | Vulkan on a GPU, or the software renderer of LVGL | The software renderer draws the UI. The log contains one warning with the reason, and the details are messages of the level `EMP_LOG_INFO`. |
| `EMP_RENDERER_VULKAN` | Vulkan on a GPU | `emp_start` or `emp_window_open` returns an error. The log contains the reason. |
| `EMP_RENDERER_SOFTWARE` | The software renderer of LVGL | The app does not use Vulkan. |

`emp_renderer_info` gives the active renderer, for example to show the user that the slower one is active.

- **Vulkan is not available** if the computer has no Vulkan library, no Vulkan 1.3, or no GPU with the necessary functions, or if the start of the GPU fails.
- **First window:** Vulkan can start and then not show images in a window. With `EMP_RENDERER_AUTO`, the first `emp_window_open` stops Vulkan and starts the software renderer, and the window opens. The theme, the fonts and the settings of the app stay. Thus call `emp_renderer_info` after the first window opened. While a window is open, the renderer does not change, and `emp_window_open` returns the error.
- **Pipelines:** a pipeline contains the compiled shaders for one kind of item. The renderer makes the pipeline of the boxes at the start, and each other one in the first frame that needs it. Thus an app without a blur never makes the pipelines of the blur. This first frame needs a little more time, and no item is missing in it. If the driver cannot make a pipeline, the renderer draws the frame again. If all tries fail, the items of this pipeline are not visible, and `emp_run` returns no error. A blur then shows the sharp pixels, and subpixel text is grayscale.
- **More GPUs:** Empennage selects a discrete GPU, then an integrated GPU, then a virtual GPU, then a device of an unknown type.
- **Drivers that draw with the CPU:** Empennage does not use them, because the software renderer of LVGL is faster and needs less memory. With `EMP_RENDERER_VULKAN`, `emp_start` returns `EMP_ERROR_NO_VULKAN` if the computer has only such a driver. Only the testkit accepts it, because the computers of CI have no GPU.

This table compares the software renderer with lavapipe, the CPU driver of Mesa. An app without a GPU would get one of them.

| Measurement | Software renderer | Vulkan with lavapipe |
| --- | --- | --- |
| Start of the app | 1 ms | 40 ms |
| First frame | 26 ms | 48 ms |
| Memory of the process | 27 MB | 134 MB |
| Full frame, 1920 x 1080, windowless | 3.8 ms, 3.8 ms of CPU time | 8.8 ms, 51.7 ms of CPU time |
| Full frame, 1920 x 1080, windowless, lavapipe with 4 threads | | 12.0 ms, 33.4 ms of CPU time |
| Change of one label, windowless | 0.04 ms, 0.04 ms of CPU time | 0.7 ms, 1.8 ms of CPU time |
| Window of 1920 x 1080 with full frames at 62 Hz | 374 ms of CPU time in one second | 4785 ms |
| The same window, one label changes in each frame | 23 ms | 426 ms |
| Window of 800 x 600 with full frames at 62 Hz | 89 ms | 1109 ms |
| The same window, one label changes in each frame | 21 ms | 301 ms |

Conditions: a release build with GCC without validation layers, Mesa 26.0.8, Ubuntu in WSL 2 on an Intel Core i9-10850K with 20 threads, and X11 windows. The UI has 60 cards (12 cards in the small window), each with a border, a shadow, a label and a button.

### Keep the pipelines for the next start

The driver compiles each pipeline. It can give the result to the app, and the app can keep it in a file for the next start. By default, Empennage writes no file. To use one, set `pipeline_cache_file`:

<!-- code: in a function -->
```c
(void)emp_start(&(emp_config_t){.pipeline_cache_file = "my_app_data/pipelines.bin"});
```

- **Path:** use a folder for the data of the app that only the user can write to. The folder must exist. The path is UTF-8, and Empennage copies it.
- **Time of the write:** `emp_stop` writes the file if the app made new pipelines. An app that ends without `emp_stop` writes no file.
- **Wrong files:** a damaged file, or a file from a different GPU or driver version, has no effect. The log contains one message of the level `EMP_LOG_INFO`, and `emp_stop` writes a new file.
- **Crash:** the new content is first in a second file with the ending `.tmp`, which then replaces the old file in one step. Thus the file never has only a part of the content.
- **Errors:** if the app cannot write the file, the log contains one warning, and the app works as without the file.
- **Effect:** many drivers also keep compiled pipelines themselves. The app then does not start faster with the file.

## A build with one renderer

The CMake options `EMP_RENDERER_VULKAN` and `EMP_RENDERER_SOFTWARE` leave out one of the renderers. `docs/build.md` describes them and gives the sizes.

| `emp_renderer_t` | Build with the software renderer only | Build with Vulkan only |
| --- | --- | --- |
| `EMP_RENDERER_AUTO` | The software renderer, without a warning | Vulkan on a GPU, without a fallback |
| `EMP_RENDERER_VULKAN` | `emp_start` returns `EMP_ERROR_NOT_SUPPORTED`. The log names `EMP_RENDERER_VULKAN`. | Vulkan on a GPU |
| `EMP_RENDERER_SOFTWARE` | The software renderer | `emp_start` returns `EMP_ERROR_NOT_SUPPORTED`. The log names `EMP_RENDERER_SOFTWARE`. |

A build without the software renderer loses two functions:

- **The fallback:** on a computer without a usable GPU, the app does not start. `emp_start` returns the error of Vulkan, for example `EMP_ERROR_NO_VULKAN`. If Vulkan cannot show images in the first window, `emp_window_open` returns the error. The log contains the reason. Use such a build only if you know the computers of your users.
- **The drawing of a canvas of LVGL:** nobody draws into the memory of the app. After `lv_canvas_init_layer` and `lv_canvas_finish_layer`, the pixels are as before, and a debug build writes one error to the log. `lv_canvas_fill_bg`, `lv_canvas_set_px` and a canvas whose pixels the app writes itself still work.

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
| Diagonal lines | It moves a line to full pixels. | The line is up to one half of a pixel to the side. |
| Lines, triangles and arcs between two pixels | It rounds the points to full pixels and the angles to full degrees. A slow needle moves in steps. | It uses the fractions. The needle moves smoothly. |
| Vertical lines with dashes | | A dash can start one pixel later. |
| Transparent lines with round ends | The end and the line cover each other. This part is darker. | No part is darker. |
| Images with a scale or a rotation | It rounds the position of each pixel down to 1/256 of a pixel. | The edge of a turned image is smoother. The size and the position are equal. |
| Images with round corners and a new color | It draws no round corners. | It draws the round corners. |
| Blur | It filters the pixels in the memory one after the other. With a radius of 8 or more, it uses only each second or third pixel, thus small squares are visible. | Equal strength, without squares |
| Blur in a layer with transparent parts | It blurs the colors, but not the opacity. The edge of an item stays sharp. | It blurs the colors and the opacity. |

**Measured:** the tests compare each page of the gallery and each component in both themes. Between the golden images of the two renderers, the largest difference is 58 from 255, at the round end of a slider. No flat area and no straight edge has a difference of more than 3.

Straight edges, square boxes, borders, the colors of a gradient at its two ends, images without a scale or a rotation, and the order of all items are equal.

LVGL moves the edge of some shadows by one half of a pixel or one pixel to the inside. This depends on the blur. The Vulkan renderer does the same, because the two shadows must have the same size. LVGL does not blur a shadow with a width of less than 4 pixels, and the Vulkan renderer does not either.

## What Vulkan draws

LVGL divides a frame into draw tasks. This table contains all types of version 9.6.1. A type without a number does not exist in the configuration of Empennage. The Vulkan renderer never uses the CPU to draw. If it does not support a draw task or a value, the item is not visible. A debug build then writes one error to the log for each different reason, for example "a gradient that does not have two colors", and a test with the testkit fails. If two items are missing for the same reason, the log contains it one time.

| Number | Type, `LV_DRAW_TASK_TYPE_...` | Vulkan | Not supported |
| --- | --- | --- | --- |
| 1 | `FILL`: boxes and gradients | yes | Gradients that are not horizontal or vertical, and gradients with more than two colors |
| 2 | `BORDER`: borders and outlines | yes | |
| 3 | `BOX_SHADOW` | yes | |
| 4, 5 | `LETTER`, `LABEL` | yes | Fonts with colored images or outlines. The renderer does not use the scale and the skew of `lv_draw_letter`. The software renderer does not use them either. Text has two shaders: one for grayscale text and one for subpixel text. See `docs/fonts.md`. |
| 6 | `IMAGE` | yes | See "Images" |
| 7 | `LAYER`: a widget with its children, for `opacity`, `clip = EMP_CLIP_ROUNDED`, rotation and scale | yes | Skew, blend modes and bitmap masks |
| 8 | `LINE` | yes | Dashes of diagonal lines. The line is then solid, as with the software renderer. |
| 9 | `ARC` | yes | Arcs that show an image |
| 10 | `TRIANGLE` | yes | The same gradients as for `FILL` |
| 11 | `MASK_RECTANGLE`: rounded clip areas | yes | |
| 12 | `MASK_BITMAP` | no | LVGL 9.6.1 does not make this task. |
| 13 | `BLUR`: `backdrop_blur`, and the shadow of an image, a line, an arc or a text | yes | |
| none | `VECTOR` | no | It needs `LV_USE_VECTOR_GRAPHIC`, which is off. |
| none | `3D` | no | It needs `LV_USE_3DTEXTURE`, which is off. |

The styles and components of Empennage do not use the parts that are not supported.

**Canvas:** the software renderer draws all that an app draws into its own memory, for example with `lv_canvas_init_layer`. A build without this renderer cannot draw it, see "A build with one renderer". The app can read these pixels immediately. The Vulkan renderer then shows the canvas as an image.

## Images

The image decoders of LVGL read a file or a variable. The renderer then copies the pixels into a texture. An image in a steady frame reads nothing and copies nothing.

- **Color formats:** `ARGB8888`, `ARGB8888_PREMULTIPLIED`, `XRGB8888`, `RGB888`, `RGB565`, `RGB565A8`, `L8`, `AL88`, `A8`, and all formats that a decoder of LVGL changes to one of them, for example `I8`. An image with only an alpha gets the color of `image_recolor`.
- **Not supported:** skew, blend modes, a color key (`colorkey`) and a bitmap mask.

### When the renderer reads an image again

The pixels in the texture stay valid until one of these events:

- The app calls `lv_image_cache_drop` for the source, or for all sources with `NULL`. **Call it after each change of the pixels or of the file, and before you release the memory of an image.** LVGL has the same rule for its own cache.
- The size, the color format or the data address in the `lv_image_dsc_t` changes.
- A new frame starts, and the source is a canvas or a draw buffer with the flag `LV_IMAGE_FLAGS_MODIFIABLE`. An app can change these pixels at any time, thus the renderer copies them in each frame that draws them. `lv_draw_buf_create` sets this flag.

### Limits

| Limit | Value | Reason |
| --- | --- | --- |
| Images with a width and a height of 128 pixels or less | They share textures of 512 x 512 pixels. | The GPU module has 1024 textures, and one draw command uses one texture. |
| Images | 2048 | The table of the images starts with 64 places at the first image, and it grows to this limit. If there is no memory for more places, the limit is the number of places that it has. |
| Larger images | 512, with 256 MB together | One image above 256 MB works if it is the only one. |

If a limit is reached, the image that the app did not use for the longest time loses its texture. The renderer reads it again when a frame needs it.

## Layers and blur

A layer has a texture with the size of its visible part. A blur needs two textures. The renderer keeps up to 64 of these textures for the next frame, and it releases a texture that no frame used for 600 frames. All windows share them. A blur always uses the pixels of its visible part only, as the software renderer does.

LVGL 9.6.1 gives no corner radius to the blur of a backdrop. `emp_backdrop.c` in the style module adds it for the style field `backdrop_blur`, thus the blur obeys the round corners of the widget with both renderers. If an app uses the LVGL style `blur_backdrop` without `emp_style_apply`, the corners outside the widget are also blurred.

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

- **Minimized and hidden windows** show nothing. The app does not wait for them, and it submits a frame only if its UI changes. Some systems do not tell the app that a window is hidden, but only give no image to it. The app then tries again each 4 ms, and after 100 ms each 250 ms, until the window is visible.
- **More windows:** all windows use one device, one queue, one glyph texture, one set of textures for images and layers, and one UI thread. Thus no window waits for the image of a different window. If the app has one window, a frame waits up to 100 ms for the next image. With more windows it waits 2 ms or less, and it shows the image later. A submission to the GPU never waits for an image, because the submissions of all windows are in one queue.
- **A new size** needs a new swapchain, and the driver makes it on the UI thread. On an AMD GPU with Windows this needs 10 ms to 20 ms. While the user changes the size of one window, the others thus show fewer frames, but they do not stop.

## Driver reset

Windows and Linux stop a GPU driver that does not answer, and start it again. An update of the driver or a computer that wakes from sleep can have the same effect. All objects on the GPU are then lost.

The Vulkan renderer finds the reset, starts Vulkan again, makes the objects again that the UI needs and draws a full frame for each window. The app does nothing. The widgets, their text and values, the focus, open dialogs, scroll positions and transitions do not change. The log contains one warning at the start of the repair and one message at its end.

- **Images:** the renderer reads each visible image again, from its file or from the memory of the app. This is the rule for an image that lost its texture, see "Images". The text module keeps the images of the glyphs, thus FreeType does not run again.
- **Time:** the windows show their last image, or black, until the repair is complete. On an AMD GPU with Windows, the repair of two windows blocks the UI thread for approximately 65 ms. On a busy computer, single repairs needed more than 1 second. The time that the driver needs for its own start is not in these numbers.
- **Memory:** a repair does not increase the memory of the app. After 200 resets of an app with two windows, the memory of the process and of the GPU was equal to the values after 10 resets. Some programs that record or draw over other windows add a layer to Vulkan, and such a layer can lose memory with each new Vulkan instance. The first try thus keeps the instance.
- **Idle app:** an idle app draws nothing, thus it does not see the reset in a frame. While the user can see a window, the renderer asks the driver each 2 seconds after the last frame if the GPU still works. This is one call without a submission and without a wait. An app whose windows are all minimized does not ask. Its next frame finds the reset.
- **All errors of Vulkan** use the same repair, for example a failed submission or a full memory of the GPU. If only a part of a frame is missing, the renderer keeps its objects and draws the frame again.

### Limit for the tries

If the repair fails, the renderer tries again. The app handles its input and its messages between two tries, and the user can close the windows.

| Rule | Value |
| --- | --- |
| Delay before each try | 0, 50, 100, 200, 400, 800, 1600, 3200, 6400 and 12800 ms |
| Tries in one series | 10, in approximately 26 seconds |
| After the last try | `emp_run` returns the error one time, for example `EMP_ERROR_GPU_LOST`. |
| If the app calls `emp_run` again | The windows stay open. After a pause of 10 seconds, a new series starts. |
| New series | The count starts at 0 again if the last try is 10 seconds or more in the past. Thus errors that come again and again also end with an error of `emp_run`, also if each repair works. |

After the error, `emp_stop` works as usual. An app that ignores the error does not use much CPU time, because of the pause.

Version 1.0 does not change to the software renderer after these tries, because windows are open.

### Lost surface

The system can also take the connection between Vulkan and one window away (`VK_ERROR_SURFACE_LOST_KHR`). The next frame then makes a new surface and a new swapchain for this window. The other windows and the objects on the GPU do not change. After three lost surfaces one after the other, the renderer uses the repair for a driver reset.

## Limits of a frame

A frame can draw approximately 100,000 items: boxes, borders, shadows, lines, images and letters. A widget usually needs one to four of them, and one for each letter. If a frame has more, the last ones are not visible, and each such frame writes one error to the log, also in a release build. The next frame works again.

The first 13,000 items use memory that exists from the start. The first larger frame allocates more memory, and the window keeps it. Thus equal frames allocate nothing.
