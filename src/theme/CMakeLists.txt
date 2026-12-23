emp_add_module(theme
  SOURCES
    emp_theme.c
    emp_theme_dark.c
    emp_theme_file.c
    emp_theme_light.c
    emp_theme_screen.c
    emp_theme_values.c
  DEPENDS core style
  LIBRARIES lvgl::lvgl)
