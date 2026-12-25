# An app that does not ask for the devtools gets no code of the theme watch, of the inspector and of the MCP server.
#   LIBRARY: the library empennage of the app
#   APP: the program of the app, which does not call emp_theme_parse

function(check_text file regex is_expected)
  file(STRINGS "${file}" lines REGEX "${regex}" LIMIT_COUNT 1)
  if(is_expected AND NOT lines)
    message(FATAL_ERROR "${file} does not contain ${regex}. This check cannot find anything.")
  elseif(NOT is_expected AND lines)
    message(FATAL_ERROR "${file} contains ${regex}.")
  endif()
endfunction()

check_text("${LIBRARY}" "emp_theme_set" TRUE)
check_text("${LIBRARY}" "emp_theme_watch|emp_inspector|emp_mcp|emp_style_describe|emp_style_read_field|emp_png_encode|emp_style_names|emp_file_state|emp_file_read" FALSE)

# The reader of theme files is a part of the library, but the linker adds it only to an app that calls it.
check_text("${LIBRARY}" "The file ends too early" TRUE)
check_text("${APP}" "more than %d base themes" TRUE)
check_text("${APP}" "The file ends too early" FALSE)
