emp_add_test(style_values MODULE style SOURCES test_style_values.c)
emp_add_test(style_apply MODULE style SOURCES test_apply.c)
emp_add_test(style_images MODULE style SOURCES test_images.c image_test.c VULKAN)
# docs/modules.md names the tickets that add VULKAN to these two tests.
emp_add_test(style_layer_images MODULE style SOURCES test_layer_images.c image_test.c)
emp_add_test(style_text_image MODULE style SOURCES test_text_image.c image_test.c)
emp_add_test(style_memory MODULE style SOURCES test_memory.c)
emp_add_test(style_tailwind_values MODULE style SOURCES test_tailwind_values.c)
emp_add_test(style_wrong_values MODULE style SOURCES test_wrong_values.c)

foreach(name IN ITEMS color_in_number color_in_keyword color_in_radius radius_in_color unknown_field)
  emp_add_compile_error_test(style_${name} MODULE style SOURCE compile_error/${name}.c)
endforeach()
if(NOT MSVC) # MSVC has no warning for this mistake. Empennage finds it while the program runs.
  emp_add_compile_error_test(style_number_in_color MODULE style SOURCE compile_error/number_in_color.c)
endif()
