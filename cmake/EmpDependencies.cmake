# Gets the pinned dependencies. Each one is skipped if the app already has its target.
# docs/build.md describes how an app or a developer supplies local copies.

include(FetchContent)
include(${CMAKE_CURRENT_LIST_DIR}/EmpPins.cmake)

set(EMP_DEPS_DIR "$ENV{EMP_DEPS_DIR}" CACHE PATH
  "Folder with local copies of the dependencies: lvgl, sdl3, freetype, mimalloc, vulkan_headers")

# Adds the dependency <name> from <repo> on GitHub. The caller sets the options of the dependency first.
# FetchContent_Declare gets all other arguments.
function(emp_fetch name repo)
  string(TOUPPER ${name} upper)
  # The old CMake version in some dependencies would ignore the options that the caller set.
  set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
  set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)
  if(EMP_DEPS_DIR AND NOT FETCHCONTENT_SOURCE_DIR_${upper})
    set(FETCHCONTENT_SOURCE_DIR_${upper} "${EMP_DEPS_DIR}/${name}")
    emp_check_local_copy("${FETCHCONTENT_SOURCE_DIR_${upper}}" ${EMP_PIN_${upper}})
  endif()
  FetchContent_Declare(${name}
    URL https://github.com/${repo}/archive/${EMP_PIN_${upper}}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    EXCLUDE_FROM_ALL
    SYSTEM
    ${ARGN})
  FetchContent_MakeAvailable(${name})
endfunction()

# Warns if a local copy is a git checkout of a different commit.
function(emp_check_local_copy dir commit)
  if(NOT EXISTS "${dir}")
    message(FATAL_ERROR "EMP_DEPS_DIR has no folder ${dir}. See docs/build.md.")
  endif()
  find_package(Git QUIET)
  if(GIT_FOUND AND EXISTS "${dir}/.git")
    execute_process(
      COMMAND ${GIT_EXECUTABLE} -c safe.directory=* -C "${dir}" rev-parse HEAD
      OUTPUT_VARIABLE head
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET)
    if(NOT head STREQUAL commit)
      message(WARNING "${dir} is at commit '${head}', but the pinned commit is ${commit}.")
    endif()
  endif()
endfunction()

function(emp_add_lvgl)
  if(TARGET lvgl::lvgl)
    return()
  endif()
  if(NOT TARGET lvgl)
    set(LV_BUILD_CONF_PATH "${PROJECT_SOURCE_DIR}/config/lv_conf.h")
    set(CONFIG_LV_BUILD_DEMOS OFF)
    set(CONFIG_LV_BUILD_EXAMPLES OFF)
    set(CONFIG_LV_USE_THORVG OFF)
    set(CONFIG_LV_USE_THORVG_INTERNAL OFF)
    set(LV_BUILD_INSTALL OFF)
    emp_fetch(lvgl lvgl/lvgl)
    # These C++ files are empty with our configuration. Without them, a C app needs no C++ linker.
    get_target_property(sources lvgl SOURCES)
    list(FILTER sources EXCLUDE REGEX "\\.cpp$")
    set_target_properties(lvgl PROPERTIES SOURCES "${sources}")
    if(MSVC)
      target_compile_options(lvgl PRIVATE /wd5287) # LVGL combines values of two enum types.
    endif()
    if(NOT EMP_RENDERER_SOFTWARE)
      target_compile_definitions(lvgl PUBLIC LV_USE_DRAW_SW=0)
    endif()
    emp_separate_sections(lvgl)
  endif()
  if(NOT TARGET lvgl::lvgl)
    add_library(lvgl::lvgl ALIAS lvgl)
  endif()
endfunction()

function(emp_add_sdl3)
  if(TARGET SDL3::SDL3)
    return()
  endif()
  set(SDL_SHARED OFF)
  set(SDL_STATIC ON)
  set(SDL_TEST_LIBRARY OFF)
  # Empennage uses SDL3 for windows and input only (ADR-0001, ADR-0004).
  set(SDL_AUDIO OFF)
  set(SDL_CAMERA OFF)
  set(SDL_GPU OFF)
  set(SDL_HAPTIC OFF)
  set(SDL_HIDAPI OFF)
  set(SDL_JOYSTICK OFF)
  set(SDL_SENSOR OFF)
  if(WIN32)
    # The software renderer uses SDL_GetWindowSurface. On Windows and X11, SDL3 shows its image without the render module.
    # On Wayland, SDL3 has only the render module for it. A Linux app selects X11 or Wayland when it starts.
    set(SDL_RENDER OFF)
  endif()
  emp_fetch(sdl3 libsdl-org/SDL)
  # SDL3 has a table with the address of each public function, thus the linker cannot remove an unused one. SDL3 gives an
  # error if the build defines SDL_DYNAMIC_API. This macro is for a check of Clang, and it also turns off the table.
  # ADR-0007 has the reasons.
  target_compile_definitions(SDL3-static PRIVATE SDL_THREAD_SAFETY_ANALYSIS)
  # Removes the YUV formats and the fast functions that change the format of an image. SDL3 then uses its slow function.
  # Empennage writes the pixels of a window itself.
  target_compile_definitions(SDL3-static PRIVATE SDL_LEAN_AND_MEAN)
  emp_separate_sections(SDL3-static)
  emp_prefer_size(SDL3-static)
endfunction()

function(emp_add_freetype)
  if(TARGET Freetype::Freetype)
    return()
  endif()
  if(NOT TARGET freetype)
    set(FT_DISABLE_BROTLI ON)
    set(FT_DISABLE_BZIP2 ON)
    set(FT_DISABLE_HARFBUZZ ON)
    set(FT_DISABLE_PNG ON)
    set(FT_DISABLE_ZLIB ON)
    set(SKIP_INSTALL_ALL ON)
    emp_fetch(freetype freetype/freetype)
    # The default method of FreeType makes some letters of a variable font colored. docs/fonts.md compares the two methods.
    target_compile_definitions(freetype PRIVATE FT_CONFIG_OPTION_SUBPIXEL_RENDERING)
    target_compile_definitions(freetype PRIVATE "FT_CONFIG_MODULES_H=<emp_freetype_modules.h>")
    target_include_directories(freetype PRIVATE "${PROJECT_SOURCE_DIR}/config")
    emp_separate_sections(freetype)
    emp_prefer_size(freetype)
  endif()
  add_library(Freetype::Freetype ALIAS freetype)
endfunction()

function(emp_add_mimalloc)
  if(TARGET mimalloc-static)
    return()
  endif()
  # The malloc of the app must not change.
  set(MI_OVERRIDE OFF)
  set(MI_BUILD_SHARED OFF)
  set(MI_BUILD_OBJECT OFF)
  set(MI_BUILD_TESTS OFF)
  # The default is C++ with MSVC. A C app would then need the C++ linker.
  set(MI_USE_CXX OFF)
  if(EMP_SANITIZE MATCHES "address")
    set(MI_TRACK ASAN)
  elseif(EMP_SANITIZE MATCHES "thread" AND CMAKE_C_COMPILER_ID MATCHES "Clang")
    set(MI_DEBUG_TSAN ON)
  endif()
  emp_fetch(mimalloc microsoft/mimalloc)
  emp_separate_sections(mimalloc-static)
endfunction()

function(emp_add_vulkan_headers)
  if(TARGET Vulkan::Headers)
    return()
  endif()
  set(VULKAN_HEADERS_ENABLE_MODULE OFF)
  emp_fetch(vulkan_headers KhronosGroup/Vulkan-Headers)
endfunction()

function(emp_add_dependencies)
  emp_add_lvgl()
  emp_add_sdl3()
  emp_add_freetype()
  emp_add_mimalloc()
  if(EMP_RENDERER_VULKAN)
    emp_add_vulkan_headers()
  endif()
endfunction()
