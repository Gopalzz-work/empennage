emp_add_module(devtools
  STANDALONE
  SOURCES
    emp_inspector.c
    emp_theme_watch.c
  DEPENDS core platform style theme
  LIBRARIES lvgl::lvgl)
