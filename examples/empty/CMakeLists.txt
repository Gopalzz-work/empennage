add_executable(example_empty main.c)
emp_target_defaults(example_empty)
target_link_libraries(example_empty PRIVATE empennage::empennage)

add_test(NAME example_empty COMMAND example_empty)
# The example opens no window. With this driver of SDL3, the test does not need a monitor.
set_tests_properties(example_empty PROPERTIES LABELS example TIMEOUT 60 ENVIRONMENT SDL_VIDEO_DRIVER=dummy)
if(NOT EMP_RENDERER_SOFTWARE)
  set_tests_properties(example_empty PROPERTIES DISABLED ON) # This driver cannot show Vulkan images.
endif()
