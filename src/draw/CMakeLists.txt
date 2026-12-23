emp_add_module(draw
  SOURCES
    emp_draw_batch.c
    emp_draw_box.c
    emp_draw_text.c
    emp_draw_unit.c
    emp_glyph_texture.c
    emp_vulkan_driver.c
  DEPENDS core platform gpu text
  LIBRARIES lvgl::lvgl Vulkan::Headers)
