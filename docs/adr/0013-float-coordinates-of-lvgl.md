# LVGL uses floats for the points of lines and the angles of arcs

## Status

Accepted

## Context

LVGL has the option `LV_USE_FLOAT` for the type `lv_value_precise_t`: the points of lines and triangles, and the angles of arcs. Its default is 0, with integers. The tip of a slow needle in a gauge then moves in visible steps. The pilot app (#40) had this problem.

The Vulkan renderer calculates with floats, thus only the input was rounded. The software renderer of LVGL rounds the values itself in both cases.

## Decision

`config/lv_conf.h` sets `LV_USE_FLOAT` to 1, if the app does not define it. `docs/build.md` shows how an app selects 0.

## Alternatives

- **Keep integers, and describe the option**: no change for an app. Rejected because each app with a gauge would meet the problem first.
- **Change it after version 1.0**: rejected because the type of a coordinate changes, and existing code can then get warnings.

## Consequences

- With the Vulkan renderer, lines, triangles and arcs can have a position between two pixels. The software renderer has no gain.
- LVGL puts the letters of an `lv_arclabel` at more exact positions. Three golden images changed.
- `examples/fetch_content` is 2,560 bytes larger (Windows, MSVC). A measurement of the draw time showed no difference above the noise.
- MSVC gives the warning C4244 if an app writes an `int32_t` variable into such a value without a cast.
