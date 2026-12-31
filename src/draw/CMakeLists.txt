# Without the Vulkan renderer, only the facts about a widget stay. emp_start needs them for each renderer.
set(vulkan_sources "")
set(vulkan_modules "")
set(vulkan_libraries "")
if(EMP_RENDERER_VULKAN)
  set(vulkan_sources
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
    emp_vulkan_driver.c)
  set(vulkan_modules gpu)
  set(vulkan_libraries Vulkan::Headers)
endif()

emp_add_module(draw
  SOURCES
    emp_widget_use.c
    ${vulkan_sources}
  DEPENDS core platform text ${vulkan_modules}
  LIBRARIES lvgl::lvgl ${vulkan_libraries})
