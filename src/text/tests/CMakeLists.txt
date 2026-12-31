# The test fonts with the names that the tests use. One name has characters that are not ASCII.
file(COPY ../inter/InterVariable.ttf fonts/ DESTINATION fonts FILES_MATCHING PATTERN "*.ttf" PATTERN "*.otf")
configure_file(fonts/blocks-regular.ttf "fonts/Schrift ä 字.ttf" COPYONLY)

# The tests of the text module. A second argument VULKAN also runs the test on the Vulkan renderer.
function(add_text_test subject)
  emp_add_test(text_${subject} MODULE text SOURCES test_${subject}.c text_test.c INTERNALS text ${ARGN})
  target_compile_definitions(test_text_${subject} PRIVATE
    TEST_FONT_DIR="${CMAKE_CURRENT_BINARY_DIR}/fonts")
endfunction()

# These tests have a font in place of the one of the library. Thus one build tests each value of the option EMP_FONT.
# Each font is one target, because two targets must not write the same C file at the same time.
emp_embed_font(latin_font InterLatin.ttf)
set_source_files_properties(../emp_no_font.c PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/..")
add_library(text_font_latin OBJECT "${latin_font}")
add_library(text_font_none OBJECT ../emp_no_font.c)
foreach(target IN ITEMS text_font_latin text_font_none)
  emp_target_defaults(${target})
  target_link_libraries(${target} PRIVATE empennage::text_headers lvgl::lvgl Freetype::Freetype)
endforeach()

function(add_text_font_test name source font)
  emp_add_test(text_${name} MODULE text SOURCES ${source} text_test.c $<TARGET_OBJECTS:text_font_${font}> INTERNALS text ${ARGN})
  target_compile_definitions(test_text_${name} PRIVATE TEST_FONT_DIR="${CMAKE_CURRENT_BINARY_DIR}/fonts")
  foreach(run IN ITEMS text_${name} text_${name}_vulkan)
    if(TEST ${run}) # The golden images are those of full Inter, thus a failure needs its own output folder.
      set_property(TEST ${run} APPEND PROPERTY
        ENVIRONMENT "EMP_TEST_OUTPUT_DIR=${PROJECT_BINARY_DIR}/test-images/text_${name}")
    endif()
  endforeach()
endfunction()

add_text_font_test(no_font test_no_font.c none)
add_text_font_test(latin test_latin.c latin)
if(EMP_FONT STREQUAL "full")
  foreach(subject added_later fallback kerning many_fonts own_font sizes weights)
    add_text_font_test(latin_${subject} test_${subject}.c latin VULKAN)
  endforeach()
endif()

foreach(subject damaged glyph_image many_weights shape)
  add_text_test(${subject})
endforeach()
foreach(subject added_later fallback kerning many_fonts open_faces own_font sizes steady_frame weights)
  add_text_test(${subject} VULKAN)
endforeach()

# It starts the app 410 times. In a sanitizer build this needs up to 15 s of CPU time, and more than 60 s if other
# programs use all processors.
set_tests_properties(text_damaged PROPERTIES TIMEOUT 300)
