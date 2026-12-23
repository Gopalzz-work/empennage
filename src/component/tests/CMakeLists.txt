# The tests of the component module. Example:
# emp_add_test(component_<subject> MODULE component SOURCES test_<subject>.c)
emp_add_test(component_accessibility MODULE component SOURCES test_accessibility.c)
emp_add_test(component_button MODULE component SOURCES test_button.c)
emp_add_test(component_button_click MODULE component SOURCES test_button_click.c)
emp_add_test(component_button_images MODULE component SOURCES test_button_images.c state_table.c)
emp_add_test(component_slider MODULE component SOURCES test_slider.c)
emp_add_test(component_slider_images MODULE component SOURCES test_slider_images.c state_table.c)
emp_add_test(component_slider_input MODULE component SOURCES test_slider_input.c INTERNALS platform)
