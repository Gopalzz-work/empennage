emp_add_test(core_start_stop MODULE core SOURCES test_start_stop.c)
emp_add_test(core_memory MODULE core SOURCES test_memory.c LIBRARIES mimalloc-static)
