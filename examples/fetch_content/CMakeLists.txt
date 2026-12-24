# A small app that downloads Empennage. This folder is a project of its own:
#   cmake -S examples/fetch_content -B build/hello
#   cmake --build build/hello --config Release

cmake_minimum_required(VERSION 3.28)
project(hello LANGUAGES C)

include(FetchContent)
FetchContent_Declare(empennage
  GIT_REPOSITORY https://github.com/Gopalzz-work/empennage.git
  GIT_TAG main # No release exists yet. The full hash of a commit gives the same code in each build.
)
FetchContent_MakeAvailable(empennage)

add_executable(hello main.c)
set_target_properties(hello PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_link_libraries(hello PRIVATE empennage::empennage)
