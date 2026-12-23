emp_add_test(core_errors_and_log MODULE core SOURCES test_errors_and_log.c INTERNALS core)
emp_add_test(core_memory MODULE core SOURCES test_memory.c INTERNALS core LIBRARIES mimalloc-static)
emp_add_test(core_system MODULE core SOURCES test_system.c INTERNALS core)
emp_add_test(core_ui_thread MODULE core SOURCES test_ui_thread.c INTERNALS core LIBRARIES SDL3::SDL3)
