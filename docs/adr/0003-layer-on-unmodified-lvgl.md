# Empennage is a layer on unmodified LVGL

Empennage must support LVGL 9.6.1 and later. We build it as a layer on unmodified LVGL, not as a fork, and we send LVGL fixes upstream. Apps can call the `lv_*` functions together with Empennage.

## Consequences

Our GPU renderer must connect to LVGL as a draw unit. The draw unit callbacks are in the private header `lv_draw_private.h`, so each LVGL release can break the renderer.
