if(NOT DEFINED SPARROW_SOURCE_DIR OR NOT DEFINED SPARROW_GLSLC_EXECUTABLE)
    message(FATAL_ERROR "SPARROW_SOURCE_DIR and SPARROW_GLSLC_EXECUTABLE are required")
endif()

set(out "${CMAKE_CURRENT_BINARY_DIR}/invalid.spv")
execute_process(
    COMMAND "${SPARROW_GLSLC_EXECUTABLE}" --target-env=vulkan1.3 -fshader-stage=frag "${SPARROW_SOURCE_DIR}/Tests/Shaders/invalid.frag" -o "${out}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE out_text
    ERROR_VARIABLE err_text
)
if(result EQUAL 0)
    message(FATAL_ERROR "invalid shader unexpectedly compiled")
endif()
string(CONCAT combined "${out_text}" "${err_text}")
string(FIND "${combined}" "invalid.frag" a)
string(FIND "${combined}" ":4" b)
if(a EQUAL -1)
    message(FATAL_ERROR "compiler error does not mention invalid.frag")
endif()
if(b EQUAL -1)
    message(FATAL_ERROR "compiler error does not mention line 4")
endif()
if(EXISTS "${out}")
    message(FATAL_ERROR "invalid.spv should not exist after a failed compile")
endif()
