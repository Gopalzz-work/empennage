# The library contains the Inter font as a C array.
set(inter_source "${CMAKE_CURRENT_BINARY_DIR}/emp_inter_font.c")
add_custom_command(
  OUTPUT "${inter_source}"
  COMMAND "${CMAKE_COMMAND}"
    -D "INPUT=${CMAKE_CURRENT_SOURCE_DIR}/inter/InterVariable.ttf" -D "OUTPUT=${inter_source}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/embed_font.cmake"
  DEPENDS inter/InterVariable.ttf embed_font.cmake
  COMMENT "Writing the Inter font as C data"
  VERBATIM)
set_source_files_properties("${inter_source}" PROPERTIES
  INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}"
  SKIP_LINTING ON)

emp_add_module(text
  SOURCES
    emp_font.c
    emp_font_file.c
    emp_font_face.c
    emp_glyph.c
    emp_kerning.c
    emp_text.c
    "${inter_source}"
  DEPENDS core
  LIBRARIES lvgl::lvgl Freetype::Freetype)
