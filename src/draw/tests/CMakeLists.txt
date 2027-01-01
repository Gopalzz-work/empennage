emp_add_test(draw_box MODULE draw SOURCES test_box.c VULKAN)
emp_add_test(draw_frames MODULE draw SOURCES test_frames.c VULKAN)
emp_add_test(draw_shapes MODULE draw SOURCES test_shapes.c VULKAN)
emp_add_test(draw_scales MODULE draw SOURCES test_scales.c VULKAN)
emp_add_test(draw_windows MODULE draw SOURCES test_windows.c VULKAN)
emp_add_test(draw_reset MODULE draw SOURCES test_reset.c image_data.c used_memory.c VULKAN_ONLY
  INTERNALS platform gpu
  LIBRARIES mimalloc-static Vulkan::Headers)
if(TARGET vulkan_spy)
  foreach(name IN ITEMS failures failed_restarts first_use changing_canvas)
    emp_add_test(draw_${name} MODULE draw SOURCES test_${name}.c failing_app.c image_data.c ${PROJECT_SOURCE_DIR}/src/platform/tests/vulkan_spy_loader.c
      VULKAN_ONLY
      INTERNALS core platform
      LIBRARIES SDL3::SDL3 Vulkan::Headers)
    emp_use_vulkan_spy(draw_${name})
  endforeach()
endif()
emp_add_test(draw_full_memory MODULE draw SOURCES test_full_memory.c VULKAN_ONLY
  INTERNALS platform gpu
  LIBRARIES Vulkan::Headers)
emp_add_test(draw_unsupported MODULE draw SOURCES test_unsupported.c VULKAN_ONLY INTERNALS core)
if(NOT EMP_RENDERER_SOFTWARE)
  emp_add_test(draw_canvas_without_software MODULE draw SOURCES test_canvas_without_software.c VULKAN_ONLY INTERNALS core)
endif()
emp_add_test(draw_images MODULE draw SOURCES test_images.c draw_test.c image_data.c VULKAN)
emp_add_test(draw_image_changes MODULE draw SOURCES test_image_changes.c draw_test.c image_data.c VULKAN
  INTERNALS gpu
  LIBRARIES Vulkan::Headers)
emp_add_test(draw_many_images MODULE draw SOURCES test_many_images.c draw_test.c VULKAN)
emp_add_test(draw_image_table MODULE draw SOURCES test_image_table.c draw_test.c VULKAN_ONLY INTERNALS core)
emp_add_test(draw_layers MODULE draw SOURCES test_layers.c draw_test.c VULKAN
  INTERNALS gpu
  LIBRARIES Vulkan::Headers)
emp_add_test(draw_window_layers MODULE draw SOURCES test_window_layers.c draw_test.c image_data.c VULKAN
  INTERNALS gpu
  LIBRARIES Vulkan::Headers)
emp_add_test(draw_blur MODULE draw SOURCES test_blur.c draw_test.c image_data.c VULKAN
  INTERNALS gpu
  LIBRARIES Vulkan::Headers)
emp_add_test(draw_lines MODULE draw SOURCES test_lines.c draw_test.c VULKAN)
emp_add_test(draw_order MODULE draw SOURCES test_order.c draw_test.c image_data.c VULKAN)
emp_add_test(draw_large_frame MODULE draw SOURCES test_large_frame.c VULKAN
  INTERNALS gpu
  LIBRARIES Vulkan::Headers)
emp_add_test(draw_text MODULE draw SOURCES test_text.c VULKAN)
emp_add_test(draw_text_many_glyphs MODULE draw SOURCES test_text_many_glyphs.c app_font.c VULKAN)
emp_add_test(draw_text_deleted_font MODULE draw SOURCES test_text_deleted_font.c app_font.c VULKAN)
emp_add_test(draw_subpixel_text MODULE draw SOURCES test_subpixel_text.c VULKAN_ONLY
  INTERNALS gpu text
  LIBRARIES Vulkan::Headers)
emp_add_test(draw_subpixel_windows MODULE draw SOURCES test_subpixel_windows.c VULKAN INTERNALS platform text)
emp_add_test(draw_memory_growth MODULE draw SOURCES test_memory_growth.c used_memory.c VULKAN LIBRARIES mimalloc-static)
