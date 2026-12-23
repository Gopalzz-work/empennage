emp_add_module(testkit
  STANDALONE
  SOURCES
    emp_check.c
  DEPENDS core style theme component
  LIBRARIES lvgl::lvgl)
