emp_add_module(core
  SOURCES
    emp_assert.c
    emp_core.c
    emp_json.c
    emp_json_write.c
    emp_log.c
    emp_lvgl_memory.c
    emp_memory.c
    emp_result.c
    emp_system.c
    emp_version.c
  LIBRARIES lvgl::lvgl mimalloc-static)
