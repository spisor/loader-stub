cmake_minimum_required(VERSION 3.19)
project(quill_loader C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/siblings/library/CMakeLists.txt)
    message(FATAL_ERROR "siblings/library is missing: check out what repo.json pins")
endif()
set(SPISOR_PROGRAM ON)
add_subdirectory(siblings/library ${PROJECT_BINARY_DIR}/siblings/library EXCLUDE_FROM_ALL)

add_executable(quill-loader src/main.c)
target_link_libraries(quill-loader PRIVATE spisor_program spisor_allocator naula)
spisor_strict_warnings(quill-loader)

enable_testing()
set(scratch ${PROJECT_BINARY_DIR}/scratch)
add_test(NAME refuses_to_run_outside_of_an_install COMMAND quill-loader open)
set_tests_properties(refuses_to_run_outside_of_an_install PROPERTIES TIMEOUT 60
    ENVIRONMENT "SPISOR_HOME=${scratch}/home;SPISOR_STATE=${scratch}/state;SPISOR_CACHE=${scratch}/cache"
    PASS_REGULAR_EXPRESSION "is not where an install stores a program")
