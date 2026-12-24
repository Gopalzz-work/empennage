# Compiler settings for Empennage code. They do not apply to the dependencies.

# Sets C11, the warnings and the undefined behavior sanitizer for one Empennage target.
function(emp_target_defaults target)
  set_target_properties(${target} PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /utf-8)
  else()
    target_compile_options(${target} PRIVATE
      -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wundef -Wvla
      -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wformat=2)
  endif()
  if(WIN32)
    # The Windows libraries call standard C functions such as fopen "deprecated", for each compiler.
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
  if(EMP_WARNINGS_AS_ERRORS)
    set_target_properties(${target} PROPERTIES COMPILE_WARNING_AS_ERROR ON)
  endif()
  if(EMP_SANITIZE MATCHES "undefined")
    target_compile_options(${target} PRIVATE -fsanitize=undefined -fno-sanitize-recover=all)
  endif()
endfunction()

# Applies EMP_SANITIZE to this folder and all folders below it.
# The dependencies get each sanitizer except the undefined behavior sanitizer, because we do not
# correct their code.
macro(emp_enable_sanitizers)
  if(EMP_SANITIZE)
    if(WIN32)
      message(FATAL_ERROR "EMP_SANITIZE needs GCC or Clang on Linux.")
    endif()
    add_link_options(-fsanitize=${EMP_SANITIZE})
    string(REPLACE "," ";" emp_dependency_sanitizers "${EMP_SANITIZE}")
    list(REMOVE_ITEM emp_dependency_sanitizers undefined)
    foreach(sanitizer IN LISTS emp_dependency_sanitizers)
      add_compile_options(-fsanitize=${sanitizer})
    endforeach()
    add_compile_options(-fno-omit-frame-pointer)
  endif()
endmacro()
