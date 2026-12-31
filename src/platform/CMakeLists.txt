set(software_sources "")
if(EMP_RENDERER_SOFTWARE)
  set(software_sources emp_software_driver.c)
endif()

# Only the testkit and the MCP server use these sources. An app does not get them.
set(png_sources "")
if(EMP_BUILD_TESTKIT OR EMP_BUILD_MCP)
  set(png_sources emp_png_file.c)
endif()

# Only the pipeline cache of the Vulkan renderer and the devtools use these sources.
set(file_sources "")
if(EMP_RENDERER_VULKAN OR EMP_BUILD_DEVTOOLS)
  set(file_sources emp_file.c)
endif()

# Only the MCP server uses these sources.
set(mcp_sources "")
set(mcp_libraries "")
if(EMP_BUILD_MCP)
  set(mcp_sources emp_local_socket.c emp_thread.c)
  if(WIN32)
    set(mcp_libraries ws2_32)
  endif()
endif()

emp_add_module(platform
  SOURCES
    emp_clipboard.c
    emp_focus.c
    emp_input.c
    emp_motion_setting.c
    emp_platform.c
    emp_post.c
    emp_sdl_clipboard.c
    emp_sdl_drag.c
    emp_sdl_monitor.c
    emp_sdl_pixel_order.c
    emp_sdl_window.c
    emp_utf8.c
    emp_vulkan_surface.c
    emp_wayland_image.c
    emp_window.c
    emp_windowless.c
    ${software_sources}
    ${png_sources}
    ${file_sources}
    ${mcp_sources}
  DEPENDS core
  LIBRARIES lvgl::lvgl SDL3::SDL3 ${mcp_libraries})

# SDL3 also finds Wayland with pkg-config. Empennage needs only the headers, because it loads the library while the app runs.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  find_package(PkgConfig QUIET)
  if(PkgConfig_FOUND)
    pkg_check_modules(EMP_WAYLAND QUIET wayland-client)
  endif()
  if(EMP_WAYLAND_FOUND)
    target_include_directories(empennage_platform SYSTEM PRIVATE ${EMP_WAYLAND_INCLUDE_DIRS})
    set_source_files_properties(emp_wayland_image.c PROPERTIES
      COMPILE_DEFINITIONS "_GNU_SOURCE;EMP_HAS_WAYLAND") # _GNU_SOURCE is for memfd_create.
  endif()
endif()
