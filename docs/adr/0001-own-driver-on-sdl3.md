# Own window and input driver on SDL3

LVGL 9.6.1 supplies a desktop driver for the SDL2 API only. That driver can run on SDL3 through `sdl2-compat`, but its EGL path (OpenGL ES and NanoVG) accepts only X11 windows. We write our own driver directly on SDL3 and do not use `sdl2-compat`. SDL3 supplies windows and input only. ADR-0004 covers the drawing.

## Considered Options

- **LVGL driver through `sdl2-compat`**: less work. Rejected because Windows gets only the SDL texture renderer.
- **GLFW**: smaller than SDL3. Rejected in favor of the touch and text input support of SDL3.
- **Our own Win32, Wayland and X11 code**: full control. Rejected because it is the most work. ADR-0014 has one small exception: on Wayland, own code shows the images of the software renderer.

## Consequences

We maintain the driver, and we must test it with each new LVGL and SDL3 release.
