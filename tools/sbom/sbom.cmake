# Writes the list of all software in Empennage (SBOM) in the CycloneDX 1.6 format.
#   cmake -D OUTPUT=empennage.cdx.json -P tools/sbom/sbom.cmake
#
# The versions come from cmake/EmpPins.cmake and version.h. The licenses are also in THIRD_PARTY.md.

cmake_minimum_required(VERSION 3.28)

if(NOT DEFINED OUTPUT)
  message(FATAL_ERROR "Set OUTPUT to the path of the new file.")
endif()
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)

# Adds one component to the variable components.
function(add_component type name version license purl)
  string(CONCAT component
    "{\"type\": \"${type}\", \"bom-ref\": \"${purl}\", \"name\": \"${name}\", \"version\": \"${version}\", "
    "\"licenses\": [{\"expression\": \"${license}\"}], \"purl\": \"${purl}\"}")
  string(JSON count LENGTH "${components}")
  string(JSON components SET "${components}" ${count} "${component}")
  string(JSON references SET "${references}" ${count} "\"${purl}\"")
  set(components "${components}" PARENT_SCOPE)
  set(references "${references}" PARENT_SCOPE)
endfunction()

set(components "[]")
set(references "[]")

set(LVGL "LVGL|MIT|lvgl/lvgl")
set(SDL3 "SDL3|Zlib|libsdl-org/SDL")
set(FREETYPE "FreeType|FTL|freetype/freetype")
set(MIMALLOC "mimalloc|MIT|microsoft/mimalloc")
set(VULKAN_HEADERS "Vulkan-Headers|Apache-2.0 OR MIT|KhronosGroup/Vulkan-Headers")

file(STRINGS "${root}/cmake/EmpPins.cmake" lines REGEX "^set\\(EMP_PIN_")
foreach(line IN LISTS lines)
  if(NOT line MATCHES "^set\\(EMP_PIN_([A-Z0-9_]+) ([0-9a-f]+)\\) *# *([^ ]+) *$")
    message(FATAL_ERROR "EmpPins.cmake has a line with a different format: ${line}")
  endif()
  set(tag "${CMAKE_MATCH_3}")
  set(commit "${CMAKE_MATCH_2}")
  if(NOT DEFINED ${CMAKE_MATCH_1})
    message(FATAL_ERROR "Add the name, the license and the repo of ${CMAKE_MATCH_1} to this script.")
  endif()
  string(REPLACE "|" ";" facts "${${CMAKE_MATCH_1}}")
  list(GET facts 0 name)
  list(GET facts 1 license)
  list(GET facts 2 repo)
  string(TOLOWER "${repo}" repo)
  add_component(library "${name}" "${tag}" "${license}" "pkg:github/${repo}@${commit}")
endforeach()
add_component(library "Inter" "4.1" "OFL-1.1" "pkg:github/rsms/inter@v4.1")
# LVGL contains these two fonts, but it does not name their versions.
add_component(library "Montserrat" "in LVGL" "OFL-1.1" "pkg:github/julietaula/montserrat")
add_component(library "Font Awesome Free" "5, in LVGL" "OFL-1.1" "pkg:github/fortawesome/font-awesome")
add_component(library "stb_image" "2.30, in SDL3" "MIT OR Unlicense" "pkg:github/nothings/stb")
add_component(library "zlib" "1.3.1, in FreeType" "Zlib" "pkg:github/madler/zlib@v1.3.1")

file(STRINGS "${root}/src/core/include/empennage/version.h" version REGEX "^#define EMP_VERSION_(MAJOR|MINOR|PATCH) [0-9]+$")
list(TRANSFORM version REPLACE "^.* " "")
list(JOIN version "." version)
set(purl "pkg:github/gopalzz-work/empennage@v${version}")
string(TIMESTAMP time "%Y-%m-%dT%H:%M:%SZ" UTC)
string(SHA256 content "${version}${components}")
string(UUID serial NAMESPACE 6ba7b811-9dad-11d1-80b4-00c04fd430c8 NAME "${content}" TYPE SHA1)

string(CONCAT sbom
  "{\"$schema\": \"http://cyclonedx.org/schema/bom-1.6.schema.json\", \"bomFormat\": \"CycloneDX\", "
  "\"specVersion\": \"1.6\", \"serialNumber\": \"urn:uuid:${serial}\", \"version\": 1, "
  "\"metadata\": {\"timestamp\": \"${time}\", \"component\": {\"type\": \"library\", \"bom-ref\": \"${purl}\", "
  "\"name\": \"Empennage\", \"version\": \"${version}\", \"licenses\": [{\"expression\": \"MIT\"}], \"purl\": \"${purl}\"}}, "
  "\"components\": ${components}, "
  "\"dependencies\": [{\"ref\": \"${purl}\", \"dependsOn\": ${references}}]}")
# This also proves that the text is correct JSON, and it gives the file a readable form.
string(JSON sbom SET "${sbom}" version 1)
file(WRITE "${OUTPUT}" "${sbom}\n")
message(STATUS "${OUTPUT}: Empennage ${version} and its dependencies")
