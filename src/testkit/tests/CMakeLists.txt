emp_add_test(testkit_allocations MODULE testkit SOURCES test_allocations.c)
emp_add_test(testkit_app MODULE testkit SOURCES test_app.c INTERNALS core platform)
emp_add_test(testkit_button_click MODULE testkit SOURCES test_button_click.c VULKAN)
emp_add_test(testkit_drawing MODULE testkit SOURCES test_drawing.c VULKAN)
emp_add_test(testkit_exit_code MODULE testkit SOURCES test_exit_code.c)
emp_add_test(testkit_find MODULE testkit SOURCES test_find.c)
emp_add_test(testkit_second_renderer NEEDS_SOFTWARE MODULE testkit SOURCES test_second_renderer.c INTERNALS platform)

# These tests need golden images that fail. An update of the golden images must not repair them, and CI must not upload
# their images.
emp_add_test(testkit_image_change NEEDS_SOFTWARE MODULE testkit SOURCES test_image_change.c image_files.c)
emp_add_test(testkit_image_damaged NEEDS_SOFTWARE MODULE testkit SOURCES test_image_damaged.c)
emp_add_test(testkit_image_missing NEEDS_SOFTWARE MODULE testkit SOURCES test_image_missing.c image_files.c)
set_tests_properties(testkit_image_change testkit_image_damaged testkit_image_missing PROPERTIES
  ENVIRONMENT_MODIFICATION
    "EMP_TEST_UPDATE_IMAGES=unset:;EMP_TEST_OUTPUT_DIR=set:${PROJECT_BINARY_DIR}/intentional-failures")
