# emp_embed_font(<variable> <file.ttf>)
# Writes a font of the folder inter as a C array. The variable gets the path of the C file. The build of the library contains one
# of these files, or emp_no_font.c. A test can contain a different one.
function(emp_embed_font variable file)
  set(folder "${PROJECT_SOURCE_DIR}/src/text")
  cmake_path(GET file STEM name)
  set(source "${CMAKE_CURRENT_BINARY_DIR}/${name}.c")
  add_custom_command(
    OUTPUT "${source}"
    COMMAND "${CMAKE_COMMAND}" -D "INPUT=${folder}/inter/${file}" -D "OUTPUT=${source}" -P "${folder}/embed_font.cmake"
    DEPENDS "${folder}/inter/${file}" "${folder}/embed_font.cmake"
    COMMENT "Writing ${file} as C data"
    VERBATIM)
  set_source_files_properties("${source}" PROPERTIES
    INCLUDE_DIRECTORIES "${folder}"
    SKIP_LINTING ON)
  set(${variable} "${source}" PARENT_SCOPE)
endfunction()

# The option EMP_FONT selects the font. docs/fonts.md describes it.
if(EMP_FONT STREQUAL "full")
  emp_embed_font(font_source InterVariable.ttf)
elseif(EMP_FONT STREQUAL "latin")
  emp_embed_font(font_source InterLatin.ttf)
else()
  set(font_source emp_no_font.c)
endif()

emp_add_module(text
  SOURCES
    emp_font.c
    emp_font_file.c
    emp_font_face.c
    emp_glyph.c
    emp_kerning.c
    emp_text.c
    "${font_source}"
  DEPENDS core
  LIBRARIES lvgl::lvgl Freetype::Freetype)
