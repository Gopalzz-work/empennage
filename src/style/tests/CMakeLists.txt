emp_add_test(style_values MODULE style SOURCES test_style_values.c)
emp_add_test(style_apply MODULE style SOURCES test_apply.c)
emp_add_test(style_apply_list MODULE style SOURCES test_apply_list.c INTERNALS style)
emp_add_test(style_images MODULE style SOURCES test_images.c image_test.c VULKAN)
emp_add_test(style_layer_images MODULE style SOURCES test_layer_images.c image_test.c VULKAN)
emp_add_test(style_text_image MODULE style SOURCES test_text_image.c image_test.c VULKAN)
emp_add_test(style_grid_changes MODULE style SOURCES test_grid_changes.c layout_check.c)
emp_add_test(style_layout_flex MODULE style SOURCES test_layout_flex.c layout_check.c)
emp_add_test(style_layout_grid MODULE style SOURCES test_layout_grid.c layout_check.c)
emp_add_test(style_layout_images MODULE style SOURCES test_layout_images.c layout_check.c VULKAN)
emp_add_test(style_layout_size MODULE style SOURCES test_layout_size.c layout_check.c)
emp_add_test(style_memory MODULE style SOURCES test_memory.c)
emp_add_test(style_tailwind_values MODULE style SOURCES test_tailwind_values.c)
emp_add_test(style_wrong_values MODULE style SOURCES test_wrong_values.c)
emp_add_test(style_states MODULE style SOURCES test_states.c VULKAN)
emp_add_test(style_widths MODULE style SOURCES test_widths.c)
emp_add_test(style_reduced_motion MODULE style SOURCES test_reduced_motion.c transition_check.c)
emp_add_test(style_transition_changes
  MODULE style
  SOURCES test_transition_changes.c transition_check.c
  INTERNALS core)
emp_add_test(style_transitions MODULE style SOURCES test_transitions.c transition_check.c)

foreach(name IN ITEMS color_in_number color_in_keyword color_in_radius radius_in_color unknown_field)
  emp_add_compile_error_test(style_${name} MODULE style SOURCE compile_error/${name}.c)
endforeach()
if(NOT MSVC) # MSVC has no warning for this mistake. Empennage finds it while the program runs.
  emp_add_compile_error_test(style_number_in_color MODULE style SOURCE compile_error/number_in_color.c)
endif()
