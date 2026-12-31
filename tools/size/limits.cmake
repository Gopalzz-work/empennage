# The largest permitted size of the program of examples/fetch_content in a release build, in bytes. docs/build.md describes
# when to change a limit.

set(EMP_SIZE_LIMIT_windows-msvc 2800000)
set(EMP_SIZE_LIMIT_linux-gcc 3450000)

# The same program with EMP_RENDERER_VULKAN=OFF
set(EMP_SIZE_LIMIT_windows-msvc-software 2680000)
set(EMP_SIZE_LIMIT_linux-gcc-software 3310000)

# The same program with EMP_RENDERER_VULKAN=OFF and EMP_FONT=none. The limit for Windows is a promise of the spec of version 1.1.
set(EMP_SIZE_LIMIT_windows-msvc-software-no-font 1800000)
set(EMP_SIZE_LIMIT_linux-gcc-software-no-font 2430000)
