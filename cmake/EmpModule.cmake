# Functions for the build list and the test list of a module. docs/build.md has examples.

# emp_add_module(<name>
#   [STANDALONE]            a separate library, empennage::<name>, that an app can leave out
#   [SOURCES <file>...]
#   [DEPENDS <module>...]   the modules whose headers this module can include
#   [LIBRARIES <target>...] the dependencies that this module can call
# )
#
# Folders of a module:
#   include/empennage/      public headers
#   internal/emp_internal/  headers for other modules
#   the module folder       sources and private headers
function(emp_add_module name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "STANDALONE" "" "SOURCES;DEPENDS;LIBRARIES")
  if(arg_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "emp_add_module(${name}): unknown argument ${arg_UNPARSED_ARGUMENTS}")
  endif()

  # The headers that this module shows to other modules.
  add_library(empennage_${name}_headers INTERFACE)
  add_library(empennage::${name}_headers ALIAS empennage_${name}_headers)
  target_include_directories(empennage_${name}_headers INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/internal)
  foreach(module IN LISTS arg_DEPENDS)
    target_link_libraries(empennage_${name}_headers INTERFACE empennage::${module}_headers)
  endforeach()

  if(arg_STANDALONE)
    emp_add_standalone_library(${name} "${arg_SOURCES}" "${arg_LIBRARIES}")
    return()
  endif()

  target_include_directories(empennage PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  if(arg_SOURCES)
    add_library(empennage_${name} OBJECT ${arg_SOURCES})
    emp_target_defaults(empennage_${name})
    target_link_libraries(empennage_${name} PRIVATE empennage::${name}_headers ${arg_LIBRARIES})
    target_sources(empennage PRIVATE $<TARGET_OBJECTS:empennage_${name}>)
    target_link_libraries(empennage PRIVATE ${arg_LIBRARIES})
  endif()
endfunction()

function(emp_add_standalone_library name sources libraries)
  if(sources)
    add_library(empennage_${name} STATIC ${sources})
    emp_target_defaults(empennage_${name})
    target_include_directories(empennage_${name} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(empennage_${name}
      PUBLIC empennage::empennage
      PRIVATE empennage::${name}_headers ${libraries})
  else()
    add_library(empennage_${name} INTERFACE)
    target_link_libraries(empennage_${name} INTERFACE empennage::empennage)
  endif()
  add_library(empennage::${name} ALIAS empennage_${name})
endfunction()

# emp_add_test(<name>
#   MODULE <module>          the label of the test: ctest -L <module>
#   SOURCES <file>...
#   [VULKAN | VULKAN_ONLY]   run the test also, or only, on the Vulkan renderer
#   [INTERNALS <module>...]  modules whose internal headers the test includes
#   [LIBRARIES <target>...]
#   [WINDOW]                 the test opens a window of the system
#   [NEEDS_SOFTWARE]         the test starts the software renderer itself, or needs it as the fallback
#   [ALONE]                  the test measures time or CPU time, thus CTest runs no other test beside it
# )
# Without WINDOW, the test gets the dummy video driver of SDL3. Thus it can call emp_start without a monitor.
# The program test_<name> passes if it returns 0. The exit code 77 means that the test was skipped.
# The golden images of the test are in the folder golden/<renderer> next to the test list.
# CTest shows the run on the Vulkan renderer as <name>_vulkan, with the additional label "vulkan". The option
# EMP_TEST_VULKAN adds these runs.
# In a build with one renderer:
# - Vulkan only: each test runs on Vulkan, and CTest shows a test with NEEDS_SOFTWARE as disabled.
# - Software only: the tests with VULKAN_ONLY and the tests with the headers of the gpu module do not exist.
function(emp_add_test name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "VULKAN;VULKAN_ONLY;NEEDS_SOFTWARE;WINDOW;ALONE" "MODULE" "SOURCES;INTERNALS;LIBRARIES")
  if(arg_UNPARSED_ARGUMENTS OR NOT arg_MODULE OR NOT arg_SOURCES OR (arg_VULKAN AND arg_VULKAN_ONLY))
    message(FATAL_ERROR "emp_add_test(${name}): use MODULE <module> SOURCES <file>... [VULKAN | VULKAN_ONLY]")
  endif()
  if(NOT EMP_RENDERER_VULKAN AND (arg_VULKAN_ONLY OR gpu IN_LIST arg_INTERNALS))
    return()
  endif()
  add_executable(test_${name} ${arg_SOURCES})
  emp_target_defaults(test_${name})
  target_link_libraries(test_${name} PRIVATE empennage::testkit ${arg_LIBRARIES})
  foreach(module IN LISTS arg_INTERNALS)
    target_link_libraries(test_${name} PRIVATE empennage::${module}_headers)
  endforeach()
  # docs/testing.md describes the golden images. CI uploads the output folder after a failure.
  set(environment
    "EMP_TEST_GOLDEN_DIR=${CMAKE_CURRENT_SOURCE_DIR}/golden"
    "EMP_TEST_OUTPUT_DIR=${PROJECT_BINARY_DIR}/test-images/${arg_MODULE}")
  if(NOT arg_WINDOW)
    list(APPEND environment SDL_VIDEO_DRIVER=dummy)
  endif()
  if(EMP_RENDERER_SOFTWARE AND NOT arg_VULKAN_ONLY)
    emp_add_test_run(${name} test_${name} "${arg_MODULE}" "${environment}")
  elseif(NOT EMP_RENDERER_SOFTWARE AND NOT arg_VULKAN AND NOT arg_VULKAN_ONLY)
    emp_add_test_run(${name} test_${name} "${arg_MODULE}" "${environment};EMP_TEST_RENDERER=vulkan")
  endif()
  if(EMP_TEST_VULKAN AND (arg_VULKAN OR arg_VULKAN_ONLY))
    emp_add_test_run(${name}_vulkan test_${name} "${arg_MODULE};vulkan"
      "${environment};EMP_TEST_RENDERER=vulkan")
    # A software driver, for example Mesa's, draws with several threads.
    set_tests_properties(${name}_vulkan PROPERTIES PROCESSORS 2)
  endif()
  # Windows on one monitor cover each other, and only one of them has the keyboard focus and the mouse. These tests run one
  # after the other, thus CTest starts them early. A higher COST comes first.
  foreach(run IN ITEMS ${name} ${name}_vulkan)
    if(arg_WINDOW AND TEST ${run})
      set_tests_properties(${run} PROPERTIES RESOURCE_LOCK emp_monitor COST 10)
    endif()
    if(arg_NEEDS_SOFTWARE AND NOT EMP_RENDERER_SOFTWARE AND TEST ${run})
      set_tests_properties(${run} PROPERTIES DISABLED ON)
    endif()
    if(arg_ALONE AND TEST ${run})
      set_tests_properties(${run} PROPERTIES RUN_SERIAL ON)
    endif()
  endforeach()
endfunction()

# Adds one run of a test program to CTest.
function(emp_add_test_run name program labels environment)
  add_test(NAME ${name} COMMAND ${program})
  set_tests_properties(${name} PROPERTIES
    LABELS "${labels}" ENVIRONMENT "${environment}" TIMEOUT 60 SKIP_RETURN_CODE 77)
endfunction()

# Gives the Vulkan library for tests to the Vulkan run of a test. src/platform/tests/vulkan_spy.h describes the library.
function(emp_use_vulkan_spy name)
  add_dependencies(test_${name} vulkan_spy)
  if(TEST ${name}_vulkan)
    # Programs that draw over other windows add their own Vulkan code to each app. Its errors are not errors of Empennage.
    set_property(TEST ${name}_vulkan APPEND PROPERTY
      ENVIRONMENT "EMP_TEST_VULKAN_SPY=$<TARGET_FILE:vulkan_spy>;VK_LOADER_LAYERS_DISABLE=~implicit~")
  endif()
endfunction()

# Gives a test its own folder for the sockets of the MCP server, thus it does not see the apps of the user or of a different test.
# The path of a socket has 107 bytes or fewer, and the build folder can be longer on Linux.
function(emp_use_socket_folder name)
  if(WIN32)
    set(folder "${PROJECT_BINARY_DIR}/${name}")
  else()
    string(SHA1 hash "${PROJECT_BINARY_DIR}")
    string(SUBSTRING "${hash}" 0 8 hash)
    set(folder "/tmp/${name}-${hash}")
  endif()
  set_property(TEST ${name} APPEND PROPERTY ENVIRONMENT "EMP_MCP_FOLDER=${folder}")
endfunction()

# emp_add_compile_error_test(<name> MODULE <module> SOURCE <file> [DEFINITIONS <name=value>... TEXT <text>])
# The test passes if the compiler reports the line with the comment "expect an error". A warning is an error here.
# The program must be correct in all other lines.
# With TEXT, the source needs no comment: the compiler must report this text. Use it for an #error in a source file of the
# module, which DEFINITIONS makes active.
function(emp_add_compile_error_test name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "MODULE;SOURCE;TEXT" "DEFINITIONS")
  if(arg_UNPARSED_ARGUMENTS OR NOT arg_MODULE OR NOT arg_SOURCE)
    message(FATAL_ERROR
      "emp_add_compile_error_test(${name}): use MODULE <module> SOURCE <file> [DEFINITIONS <name=value>... TEXT <text>]")
  endif()
  add_library(compile_error_${name} OBJECT EXCLUDE_FROM_ALL ${arg_SOURCE})
  emp_target_defaults(compile_error_${name})
  # Editors and the code rule checks must not see the wrong code.
  set_target_properties(compile_error_${name} PROPERTIES
    COMPILE_WARNING_AS_ERROR ON
    EXPORT_COMPILE_COMMANDS OFF)
  target_link_libraries(compile_error_${name} PRIVATE empennage::empennage empennage::${arg_MODULE}_headers)
  target_compile_definitions(compile_error_${name} PRIVATE ${arg_DEFINITIONS})
  add_test(NAME compile_error_${name} COMMAND ${CMAKE_COMMAND}
    -D "SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/${arg_SOURCE}"
    -D "BUILD_DIR=${CMAKE_BINARY_DIR}"
    -D "TARGET=compile_error_${name}"
    -D "CONFIG=$<CONFIG>"
    -D "GENERATOR=${CMAKE_GENERATOR}"
    -D "TEXT=${arg_TEXT}"
    -P "${PROJECT_SOURCE_DIR}/cmake/EmpExpectCompileError.cmake")
  # Two builds cannot use the same build folder at the same time.
  set_tests_properties(compile_error_${name} PROPERTIES
    LABELS ${arg_MODULE} TIMEOUT 120 RESOURCE_LOCK emp_build_folder)
endfunction()
