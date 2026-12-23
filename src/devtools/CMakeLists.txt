emp_add_module(devtools
  STANDALONE
  SOURCES
    emp_inspector.c
    emp_inspector_box.c
    emp_inspector_text.c
    emp_theme_watch.c
  DEPENDS core platform style theme
  LIBRARIES lvgl::lvgl)
