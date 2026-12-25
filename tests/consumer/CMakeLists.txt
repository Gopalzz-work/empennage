# A separate app that supplies its own LVGL and SDL3. It is not part of the Empennage build:
#   cmake -S tests/consumer -B build/consumer
#   cmake --build build/consumer --config Debug
#   ctest --test-dir build/consumer -C Debug

cmake_minimum_required(VERSION 3.28)

# Empennage must work in an app that uses C only.
project(consumer LANGUAGES C)

include(FetchContent)
include(../../cmake/EmpPins.cmake)

set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)

set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h")
set(CONFIG_LV_BUILD_DEMOS OFF)
set(CONFIG_LV_BUILD_EXAMPLES OFF)
set(CONFIG_LV_USE_THORVG OFF)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)

FetchContent_Declare(app_lvgl
  URL https://github.com/lvgl/lvgl/archive/${EMP_PIN_LVGL}.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP FALSE EXCLUDE_FROM_ALL SYSTEM)
FetchContent_Declare(app_sdl3
  URL https://github.com/libsdl-org/SDL/archive/${EMP_PIN_SDL3}.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP FALSE EXCLUDE_FROM_ALL SYSTEM)
FetchContent_MakeAvailable(app_lvgl app_sdl3)

add_subdirectory(../.. empennage)

# Empennage must not get a second copy.
foreach(name IN ITEMS lvgl sdl3)
  if(DEFINED ${name}_SOURCE_DIR OR EXISTS "${FETCHCONTENT_BASE_DIR}/${name}-build")
    message(FATAL_ERROR "Empennage added its own ${name}, although the app supplies one.")
  endif()
endforeach()

add_executable(consumer main.c)
set_target_properties(consumer PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_link_libraries(consumer PRIVATE empennage::empennage SDL3::SDL3)

enable_testing()
add_test(NAME consumer COMMAND consumer)
# The app opens no window. With this driver of SDL3, the test does not need a monitor.
set_tests_properties(consumer PROPERTIES ENVIRONMENT SDL_VIDEO_DRIVER=dummy)

# EMP_BUILD_DEVTOOLS and EMP_BUILD_MCP are off, as in each app that does not set it.
add_test(NAME no_devtools COMMAND ${CMAKE_COMMAND}
  -D "LIBRARY=$<TARGET_FILE:empennage>"
  -D "APP=$<TARGET_FILE:consumer>"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/check_no_devtools.cmake")
