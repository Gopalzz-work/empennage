# The test fonts with the names that the tests use. One name has characters that are not ASCII.
file(COPY ../inter/InterVariable.ttf fonts/ DESTINATION fonts FILES_MATCHING PATTERN "*.ttf" PATTERN "*.otf")
configure_file(fonts/blocks-regular.ttf "fonts/Schrift ä 字.ttf" COPYONLY)

# The tests of the text module. A second argument VULKAN also runs the test on the Vulkan renderer.
function(add_text_test subject)
  emp_add_test(text_${subject} MODULE text SOURCES test_${subject}.c text_test.c INTERNALS text ${ARGN})
  target_compile_definitions(test_text_${subject} PRIVATE
    TEST_FONT_DIR="${CMAKE_CURRENT_BINARY_DIR}/fonts")
endfunction()

foreach(subject damaged glyph_image many_weights shape)
  add_text_test(${subject})
endforeach()
foreach(subject added_later fallback kerning many_fonts open_faces own_font sizes steady_frame weights)
  add_text_test(${subject} VULKAN)
endforeach()

# It starts the app 410 times. In a sanitizer build this needs up to 15 s of CPU time, and more than 60 s if other
# programs use all processors.
set_tests_properties(text_damaged PROPERTIES TIMEOUT 300)
