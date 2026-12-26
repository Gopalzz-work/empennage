# Runs clang-tidy on one source file and compiles it to LLVM text. CMakeLists.txt puts this script before each compile command:
#   cmake -D CLANG_TIDY=<program> -D KEEP=<folder> -D ROOT=<repo> -P check_file.cmake -- <compile command>
# The folder KEEP/passed has the LLVM text of each file that passed. The name is a hash of all inputs of the two tools.
# A file with a finding is never in the folder, thus each run reports the finding again.

cmake_minimum_required(VERSION 3.28)

set(passed_folder "${KEEP}/passed")
set(headers_folder "${KEEP}/headers")

# --- The compile command

set(command "")
set(object "")
set(is_command FALSE)
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(index RANGE ${last})
  set(argument "${CMAKE_ARGV${index}}")
  if(is_command)
    if(argument MATCHES ";")
      message(FATAL_ERROR "The code rule checks cannot use an argument with a semicolon: ${argument}")
    endif()
    list(APPEND command "${argument}")
  elseif(argument STREQUAL "--")
    set(is_command TRUE)
  endif()
endforeach()

# The end of the command is in CMakeLists.txt: -S -emit-llvm -o <object> <source>
list(POP_BACK command source object option_o option_llvm option_s)
if(NOT "${option_s} ${option_llvm} ${option_o}" STREQUAL "-S -emit-llvm -o")
  message(FATAL_ERROR "check_file.cmake does not know this compile command: ${command}")
endif()
# Ninja needs the options for the list of headers. The place of the object file has no effect on the result.
set(arguments "${command}")
list(FIND arguments "-MD" index)
if(index EQUAL -1)
  message(FATAL_ERROR "The compile command has no -MD: ${command}")
endif()
list(SUBLIST arguments ${index} 5 depfile_arguments)
list(SUBLIST depfile_arguments 4 1 depfile)
if(NOT depfile_arguments MATCHES "^-MD;-MT;[^;]*;-MF;[^;]*$")
  message(FATAL_ERROR "check_file.cmake does not know these options: ${depfile_arguments}")
endif()
foreach(number RANGE 4)
  list(REMOVE_AT arguments ${index})
endforeach()

# --- The hash

# Hashes the full text of each file of this repo that the source includes, because NOLINT is a comment and the preprocessed text
# has no comments. A dependency and a system header have no findings, thus their preprocessed text is sufficient.
function(hash_files out)
  # The list of headers is a make rule: <object>: <file> <file> ... A line can end with a backslash.
  file(READ "${depfile}" text)
  string(REGEX REPLACE "\\\\\r?\n" " " text "${text}")
  string(REPLACE "\\ " "?" text "${text}")
  string(REGEX REPLACE "^.*:[ \t\r\n]" "" text "${text}")
  string(REPLACE "\\" "/" text "${text}")
  string(REGEX MATCHALL "[^ \t\r\n]+" files "${text}")
  set(hashes "")
  set(has_source FALSE)
  foreach(file IN LISTS files)
    string(REPLACE "?" " " file "${file}")
    cmake_path(ABSOLUTE_PATH file NORMALIZE)
    cmake_path(IS_PREFIX ROOT "${file}" is_in_repo)
    cmake_path(IS_PREFIX headers_folder "${file}" is_dependency)
    if(is_in_repo AND NOT is_dependency)
      file(SHA256 "${file}" hash)
      string(APPEND hashes "\n${file} ${hash}")
      if(file STREQUAL source_path)
        set(has_source TRUE)
      endif()
    endif()
  endforeach()
  if(NOT has_source)
    message(FATAL_ERROR "The list of headers does not have the source file: ${depfile}")
  endif()
  set(${out} "${hashes}" PARENT_SCOPE)
endfunction()

# The preprocessed text has all code and all macros, also of the system headers.
set(preprocessed "${object}.i")
execute_process(
  COMMAND ${command} -E -dD -o "${preprocessed}" "${source}"
  OUTPUT_VARIABLE output ERROR_VARIABLE output RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(NOTICE "${output}")
  message(FATAL_ERROR "The preprocessor failed: ${source}")
endif()
file(SHA256 "${preprocessed}" preprocessed_hash)
file(REMOVE "${preprocessed}")
cmake_path(CONVERT "${source}" TO_CMAKE_PATH_LIST source_path)
cmake_path(ABSOLUTE_PATH source_path NORMALIZE)
hash_files(hashes)
string(SHA256 key "${arguments}\n${source}\n${preprocessed_hash}${hashes}")
set(passed "${passed_folder}/${key}.ll")

# Many tests use the same source file. Only the first one must do the work.
file(LOCK "${passed_folder}/${key}.lock" GUARD PROCESS RESULT_VARIABLE ignored TIMEOUT 300)
if(EXISTS "${passed}")
  file(COPY_FILE "${passed}" "${object}")
  file(TOUCH "${passed}") # check.cmake deletes a file that no check used for a long time.
  return()
endif()

# --- The check

execute_process(
  COMMAND "${CLANG_TIDY}" --quiet --header-filter=.* --extra-arg-before=--driver-mode=gcc "${source}" -- ${command}
  OUTPUT_VARIABLE output ERROR_VARIABLE error_output RESULT_VARIABLE result)
if(NOT result EQUAL 0 OR NOT output STREQUAL "")
  message(NOTICE "${output}${error_output}")
  message(FATAL_ERROR "clang-tidy rejects ${source}")
endif()
execute_process(
  COMMAND ${command} -S -emit-llvm -o "${object}" "${source}"
  OUTPUT_VARIABLE output ERROR_VARIABLE output RESULT_VARIABLE result)
if(NOT result EQUAL 0 OR NOT output STREQUAL "")
  message(NOTICE "${output}")
  message(FATAL_ERROR "Clang rejects ${source}")
endif()

# A person can change a file during the check.
hash_files(new_hashes)
if(new_hashes STREQUAL hashes)
  file(COPY_FILE "${object}" "${passed}.new")
  file(RENAME "${passed}.new" "${passed}")
endif()
