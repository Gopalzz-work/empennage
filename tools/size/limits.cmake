# The largest permitted size of the program of examples/fetch_content in a release build, in bytes. docs/build.md describes
# when to change a limit.

set(EMP_SIZE_LIMIT_windows-msvc 2800000)
set(EMP_SIZE_LIMIT_linux-gcc 3600000)

# The same program with EMP_RENDERER_VULKAN=OFF
set(EMP_SIZE_LIMIT_windows-msvc-software 2680000)
set(EMP_SIZE_LIMIT_linux-gcc-software 3460000)
