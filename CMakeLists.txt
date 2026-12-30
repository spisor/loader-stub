cmake_minimum_required(VERSION 3.19)
project(quill_loader C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/siblings/library/CMakeLists.txt)
    message(FATAL_ERROR "siblings/library is missing: check out what repo.json pins")
endif()
option(QUILL_LOADER_TESTS "Build the test, and the host proof kit it runs on" ON)
set(SPISOR_HOST_PROOF_KIT ${QUILL_LOADER_TESTS})
set(SPISOR_PROGRAM ON)
add_subdirectory(siblings/library ${PROJECT_BINARY_DIR}/siblings/library EXCLUDE_FROM_ALL)

add_executable(quill-loader src/main.c)
target_link_libraries(quill-loader PRIVATE spisor_program spisor_allocator)
spisor_strict_warnings(quill-loader)

if(QUILL_LOADER_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
