emp_add_module(draw
  SOURCES
    emp_draw_batch.c
    emp_draw_blur.c
    emp_draw_box.c
    emp_draw_color.c
    emp_draw_image.c
    emp_draw_image_source.c
    emp_draw_image_store.c
    emp_draw_layer.c
    emp_draw_line.c
    emp_draw_repair.c
    emp_draw_text.c
    emp_draw_texture_pool.c
    emp_draw_unit.c
    emp_draw_unsupported.c
    emp_glyph_texture.c
    emp_vulkan_driver.c
    emp_widget_use.c
  DEPENDS core platform gpu text
  LIBRARIES lvgl::lvgl Vulkan::Headers)
