emp_add_module(testkit
  STANDALONE
  SOURCES
    emp_check.c
    emp_check_image.c
    emp_test_app.c
    emp_test_find.c
    emp_test_input.c
  DEPENDS core platform component
  LIBRARIES lvgl::lvgl)
