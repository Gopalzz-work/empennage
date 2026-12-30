# The build stops if LVGL has SDL2 code

## Status

Accepted

## Context

Empennage uses SDL3 (ADR-0001). An app can supply its own LVGL, and `LV_USE_SDL` or `LV_USE_DRAW_SDL` in its `lv_conf.h` adds code that needs SDL2. SDL2 and SDL3 have public functions with the same names and different arguments. The linker gives no warning, and the pilot app (#40) crashed. Ticket #99 has the report.

## Decision

`emp_lvgl_memory.c` has an `#error` for each of the two options. It is in release 1.0, because an app that builds with 1.0 must also build with 1.1.

## Alternatives

- **Only a rule in the docs**: rejected because the mistake gives no warning, and the crash does not name its cause.

## Consequences

- An app that turns on one of the options does not build, also if it never calls this code.
- The check does not find an app that links SDL2 itself. `docs/build.md` has the rule.
