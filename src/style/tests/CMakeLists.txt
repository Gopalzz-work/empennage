emp_add_test(style_values MODULE style SOURCES test_style_values.c)

foreach(name IN ITEMS color_in_number color_in_keyword color_in_radius radius_in_color unknown_field)
  emp_add_compile_error_test(style_${name} MODULE style SOURCE compile_error/${name}.c)
endforeach()
if(NOT MSVC) # MSVC has no warning for this mistake. Empennage finds it while the program runs.
  emp_add_compile_error_test(style_number_in_color MODULE style SOURCE compile_error/number_in_color.c)
endif()
