emp_add_module(theme
  SOURCES
    emp_color_space.c
    emp_json.c
    emp_theme.c
    emp_theme_dark.c
    emp_theme_file.c
    emp_theme_file_index.c
    emp_theme_file_values.c
    emp_theme_light.c
    emp_theme_screen.c
    emp_theme_values.c
  DEPENDS core style
  LIBRARIES lvgl::lvgl)
