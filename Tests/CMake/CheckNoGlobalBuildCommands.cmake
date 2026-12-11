if(NOT DEFINED SPARROW_SOURCE_DIR)
    message(FATAL_ERROR "SPARROW_SOURCE_DIR is required")
endif()

set(first_party_cmake_files
    "${SPARROW_SOURCE_DIR}/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Platform/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Core/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Editor/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Sample/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Sample/SandBox/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Tests/CMakeLists.txt"
)

# Match only directory-scoped commands at the start of a line, so target_*
# commands (target_include_directories, target_link_libraries, ...) do not
# trigger false positives from substring matching.
set(forbidden_command_pattern
    "^[ \t]*(include_directories|link_directories|link_libraries|add_definitions)[ \t]*\\("
)

foreach(cmake_file IN LISTS first_party_cmake_files)
    file(STRINGS "${cmake_file}" cmake_lines)
    foreach(cmake_line IN LISTS cmake_lines)
        string(REGEX MATCH "${forbidden_command_pattern}" forbidden_match "${cmake_line}")
        if(NOT forbidden_match STREQUAL "")
            message(FATAL_ERROR "${cmake_file} contains forbidden command: ${forbidden_match}")
        endif()
    endforeach()
endforeach()
