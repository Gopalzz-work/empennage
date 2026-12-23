emp_add_module(text
  SOURCES
    emp_font.c
    emp_glyph.c
    emp_text.c
  DEPENDS core
  LIBRARIES lvgl::lvgl Freetype::Freetype)
