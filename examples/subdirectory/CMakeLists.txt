# A small app that has the source code of Empennage in a folder. This folder is a project of its own:
#   cmake -S examples/subdirectory -B build/counter
#   cmake --build build/counter --config Release

cmake_minimum_required(VERSION 3.28)
project(counter LANGUAGES C)

# In your app, this can be a git submodule, for example third_party/empennage.
set(EMPENNAGE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH "Folder with the source code of Empennage")
add_subdirectory("${EMPENNAGE_DIR}" empennage)

add_executable(counter main.c)
set_target_properties(counter PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_link_libraries(counter PRIVATE empennage::empennage)
