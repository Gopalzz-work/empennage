emp_add_test(core_errors_and_log MODULE core SOURCES test_errors_and_log.c INTERNALS core)
emp_add_test(core_json_write MODULE core SOURCES test_json_write.c INTERNALS core)
emp_add_test(core_memory NEEDS_SOFTWARE MODULE core SOURCES test_memory.c INTERNALS core LIBRARIES mimalloc-static)
emp_add_test(core_system NEEDS_SOFTWARE MODULE core SOURCES test_system.c INTERNALS core)
emp_add_test(core_ui_thread NEEDS_SOFTWARE MODULE core SOURCES test_ui_thread.c INTERNALS core LIBRARIES SDL3::SDL3)

# An LVGL with SDL2 code must not compile together with Empennage, which uses SDL3.
set(sdl_options LV_USE_SDL)
if(EMP_RENDERER_SOFTWARE)
  list(APPEND sdl_options LV_USE_DRAW_SDL) # LVGL itself rejects this option without its software renderer.
endif()
foreach(option IN LISTS sdl_options)
  string(TOLOWER "${option}" name)
  emp_add_compile_error_test(core_${name}
    MODULE core
    SOURCE ../emp_lvgl_memory.c
    DEFINITIONS ${option}=1
    TEXT "Set ${option} to 0 in lv_conf.h.")
endforeach()
