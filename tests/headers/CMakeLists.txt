# Each header must compile alone. A source file with only one #include proves this in each build.

function(emp_check_headers target prefix)
  set(sources "")
  foreach(header IN LISTS ARGN)
    cmake_path(GET header STEM name)
    set(source "${CMAKE_CURRENT_BINARY_DIR}/${target}/${name}.c")
    file(CONFIGURE OUTPUT "${source}" CONTENT "#include <${prefix}/${name}.h>\n")
    list(APPEND sources "${source}")
  endforeach()
  add_library(${target} OBJECT ${sources})
  emp_target_defaults(${target})
endfunction()

set(public_headers "")
set(internal_headers "")
set(internal_libraries "")
foreach(module IN LISTS emp_modules)
  file(GLOB headers CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/${module}/include/empennage/*.h")
  list(APPEND public_headers ${headers})
  file(GLOB headers CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/${module}/internal/emp_internal/*.h")
  list(APPEND internal_headers ${headers})
  list(APPEND internal_libraries empennage::${module}_headers)
endforeach()

# An app needs only these libraries.
emp_check_headers(public_headers empennage ${public_headers})
target_link_libraries(public_headers PRIVATE empennage::empennage empennage::testkit)
if(EMP_BUILD_DEVTOOLS)
  target_link_libraries(public_headers PRIVATE empennage::devtools)
endif()
if(EMP_BUILD_MCP)
  target_link_libraries(public_headers PRIVATE empennage::mcp)
endif()

emp_check_headers(internal_headers emp_internal ${internal_headers})
target_link_libraries(internal_headers PRIVATE ${internal_libraries} lvgl::lvgl
  $<$<BOOL:${EMP_RENDERER_VULKAN}>:Vulkan::Headers>)
