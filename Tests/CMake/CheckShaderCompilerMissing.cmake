if(NOT DEFINED SPARROW_SOURCE_DIR)
    message(FATAL_ERROR "SPARROW_SOURCE_DIR is required")
endif()

set(build_dir "${CMAKE_CURRENT_BINARY_DIR}/shader-missing")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${SPARROW_SOURCE_DIR}" -B "${build_dir}"
        -DSPARROW_GLSLC_EXECUTABLE=Z:/missing/glslc.exe
        -DBUILD_TESTING=OFF
        -DSPARROW_BUILD_SAMPLES=OFF
    RESULT_VARIABLE result
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
)
if(result EQUAL 0)
    message(FATAL_ERROR "configure unexpectedly succeeded with a missing glslc")
endif()
string(CONCAT combined "${out}" "${err}")
string(FIND "${combined}" "glslc" g)
string(FIND "${combined}" "Vulkan SDK" v)
if(g EQUAL -1)
    message(FATAL_ERROR "missing-compiler error does not mention glslc")
endif()
if(v EQUAL -1)
    message(FATAL_ERROR "missing-compiler error does not mention Vulkan SDK")
endif()
