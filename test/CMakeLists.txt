add_executable(quill quill.c)
spisor_strict_warnings(quill)

spisor_add_host_proof(NAME quill_loader_test SOURCES quill_loader_test.c)
target_compile_definitions(quill_loader_test PRIVATE QUILL_PATH="$<TARGET_FILE:quill>"
    QUILL_LOADER_PATH="$<TARGET_FILE:quill-loader>" HOST_JSON_PATH="${PROJECT_SOURCE_DIR}/host.json"
    WEIVEL_CORE_PATH="$<TARGET_FILE:weivel_core_shared>" WEIVEL_CORE_NAME="$<TARGET_FILE_NAME:weivel_core_shared>"
    RUNTIME_PATH="$<TARGET_FILE:runtime>"
    RUNTIME_DECLARATION_PATH="${spisor_library_SOURCE_DIR}/runtime/library.json")
add_dependencies(quill_loader_test quill quill-loader weivel_core_shared runtime)
set_tests_properties(quill_loader_test PROPERTIES TIMEOUT 600)
