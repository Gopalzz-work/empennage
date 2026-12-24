# Compares the docs with the code:
# - docs/tailwind.md has one row for each field of a style, and it uses only names that exist.
# - docs/errors.md has one row for each error code.
# - The README has the versions of the dependencies.
# - Each link to a file leads to a file.
# - THIRD_PARTY.md has one row for each dependency.
# - docs/versioning.md has one row for each public header, and each public name starts with emp_ or EMP_.
#   cmake -P tests/docs/check_facts.cmake

cmake_minimum_required(VERSION 3.28)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)

function(report text)
  message(SEND_ERROR "${text}")
endfunction()

# The first column of the tables in a document, without the back quotes
function(read_rows out document pattern)
  file(STRINGS "${root}/${document}" lines REGEX "^\\| `${pattern}` \\|")
  set(rows "")
  foreach(line IN LISTS lines)
    string(REGEX REPLACE "^\\| `([^`]*)`.*" "\\1" row "${line}")
    list(APPEND rows "${row}")
  endforeach()
  set(${out} "${rows}" PARENT_SCOPE)
endfunction()

function(compare_rows document rows names smallest_count)
  list(LENGTH names count)
  if(count LESS smallest_count)
    report("The check found only ${count} names for ${document}. It does not understand the header.")
  endif()
  foreach(name IN LISTS names)
    if(NOT name IN_LIST rows)
      report("${document} has no row for ${name}.")
    endif()
  endforeach()
  foreach(row IN LISTS rows)
    if(NOT row IN_LIST names)
      report("${document} has a row for ${row}, which does not exist.")
    endif()
  endforeach()
  set(unique "${rows}")
  list(REMOVE_DUPLICATES unique)
  if(NOT unique STREQUAL rows)
    report("${document} has two rows for one name.")
  endif()
endfunction()

# --- Styles
file(STRINGS "${root}/src/style/include/empennage/style_fields.inc" lines REGEX "^[a-z_]+ [a-z_]+(\\[[A-Z_]+\\])?;")
set(fields "")
foreach(line IN LISTS lines)
  string(REGEX REPLACE "^[a-z_]+ ([a-z_]+).*" "\\1" field "${line}")
  list(APPEND fields "${field}")
endforeach()
read_rows(rows docs/tailwind.md "[a-z_]+")
compare_rows(docs/tailwind.md "${rows}" "${fields}" 60)

set(headers "")
foreach(header IN ITEMS style/include/empennage/style.h style/include/empennage/tokens.h
    style/include/empennage/palette.h core/include/empennage/limits.h)
  file(READ "${root}/src/${header}" text)
  string(APPEND headers "${text}")
endforeach()
file(READ "${root}/docs/tailwind.md" text)
string(REGEX MATCHALL "EMP_[A-Z0-9_]*[A-Z0-9]" names "${text}")
list(REMOVE_DUPLICATES names)
foreach(name IN LISTS names)
  if(NOT headers MATCHES "[^A-Z0-9_]${name}[^A-Z0-9_]")
    report("docs/tailwind.md uses ${name}, which does not exist.")
  endif()
endforeach()

# --- Errors
file(READ "${root}/src/core/include/empennage/core.h" text)
string(REGEX MATCHALL "\n    EMP_(OK|ERROR_[A-Z_]+)" codes "${text}")
list(TRANSFORM codes STRIP)
read_rows(rows docs/errors.md "EMP_[A-Z_]+")
compare_rows(docs/errors.md "${rows}" "${codes}" 15)

# --- Versions. The comments in EmpPins.cmake have the release tags.
file(READ "${root}/README.md" readme)
file(STRINGS "${root}/cmake/EmpPins.cmake" lines REGEX "^set\\(EMP_PIN_")
list(LENGTH lines count)
if(NOT count EQUAL 5)
  report("The check found ${count} dependencies in EmpPins.cmake. Correct the README and this number.")
endif()
foreach(line IN LISTS lines)
  string(REGEX REPLACE ".*# *([^ ]+) *$" "\\1" tag "${line}")
  string(FIND "${readme}" "\`${tag}\`" position)
  if(position EQUAL -1)
    report("README.md does not name the version ${tag}.")
  endif()
endforeach()

# --- Licenses
file(STRINGS "${root}/THIRD_PARTY.md" rows REGEX "^\\| ")
foreach(line IN LISTS lines)
  string(REGEX REPLACE ".*# *([^ ]+) *$" "\\1" tag "${line}")
  if(NOT rows MATCHES "`${tag}`")
    report("THIRD_PARTY.md does not name the version ${tag}.")
  endif()
endforeach()

# --- The public API
file(GLOB headers RELATIVE "${root}" "${root}/src/*/include/empennage/*.h")
set(header_names "")
foreach(header IN LISTS headers)
  cmake_path(GET header FILENAME name)
  list(APPEND header_names "${name}")
endforeach()
read_rows(rows docs/versioning.md "[a-z_]+\\.h")
compare_rows(docs/versioning.md "${rows}" "${header_names}" 25)

set(name_count 0)
foreach(header IN LISTS headers)
  file(READ "${root}/${header}" text)
  # A list of CMake has a special use for these characters.
  string(REGEX REPLACE "[][]" " " text "${text}")
  string(REPLACE ";" "@" text "${text}")
  string(REGEX REPLACE "/\\*([^*]|\\*+[^*/])*\\*+/" "" text "${text}")
  # Macros, functions, types, tags and enum constants
  string(REGEX MATCHALL "\n# *define +[A-Za-z0-9_]+" macros "${text}")
  string(REGEX MATCHALL "\n[a-z][A-Za-z0-9_ ]*[ *][A-Za-z0-9_]+\\(" functions "${text}")
  string(REGEX MATCHALL "\n(} *|typedef [^@({]*[ *])[A-Za-z0-9_]+@" types "${text}")
  string(REGEX MATCHALL "\ntypedef [^@{]*\\(\\*[A-Za-z0-9_]+\\)" callbacks "${text}")
  string(REGEX MATCHALL "(enum|struct|union) +[A-Za-z0-9_]+ *{" tags "${text}")
  string(REGEX MATCHALL "\n    [A-Z][A-Z0-9_]+ *[,=\n]" constants "${text}")
  foreach(found IN LISTS macros functions types callbacks tags constants)
    string(REGEX REPLACE "[^A-Za-z0-9_]+$" "" found "${found}")
    string(REGEX REPLACE "^.*[^A-Za-z0-9_]" "" name "${found}")
    math(EXPR name_count "${name_count} + 1")
    if(NOT name MATCHES "^(emp_|EMP_|EMPENNAGE_)")
      report("${header} has the public name ${name}. It must start with emp_ or EMP_.")
    endif()
  endforeach()
endforeach()
if(name_count LESS 500)
  report("The check found only ${name_count} public names. It does not understand the headers.")
endif()

# --- Links
file(GLOB documents RELATIVE "${root}" "${root}/docs/*.md")
foreach(document IN LISTS documents ITEMS README.md)
  file(STRINGS "${root}/${document}" lines REGEX "\\]\\(")
  cmake_path(GET document PARENT_PATH folder)
  foreach(line IN LISTS lines)
    string(REGEX MATCHALL "\\]\\([^)]*\\)" links "${line}")
    foreach(link IN LISTS links)
      string(REGEX REPLACE "^\\]\\(([^)#]*).*" "\\1" path "${link}")
      if(NOT path STREQUAL "" AND NOT path MATCHES "^https?:" AND NOT EXISTS "${root}/${folder}/${path}")
        report("${document} has a link to ${path}, which does not exist.")
      endif()
    endforeach()
  endforeach()
endforeach()
