emp_add_module(style
  SOURCES
    emp_motion.c
    emp_style.c
    emp_style_describe.c
    emp_style_tokens.c
  DEPENDS core text
  LIBRARIES lvgl::lvgl)
