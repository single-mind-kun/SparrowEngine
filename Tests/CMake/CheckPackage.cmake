# Runs CPack for the current configuration and verifies the produced ZIP is
# non-empty and wraps the expected install layout under a single top-level
# directory (runtime, shaders, headers, licenses, CMake package).
if(NOT DEFINED SPARROW_BINARY_DIR OR NOT DEFINED CONFIG)
    message(FATAL_ERROR "SPARROW_BINARY_DIR and CONFIG are required")
endif()

set(package_dir "${SPARROW_BINARY_DIR}/_package/${CONFIG}")
file(REMOVE_RECURSE "${package_dir}")
file(MAKE_DIRECTORY "${package_dir}")

execute_process(COMMAND "${CMAKE_CPACK_COMMAND}" -C "${CONFIG}" --config "${SPARROW_BINARY_DIR}/CPackConfig.cmake"
    WORKING_DIRECTORY "${package_dir}"
    RESULT_VARIABLE r OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "cpack failed:\n${out}\n${err}")
endif()

file(GLOB zips "${package_dir}/*.zip")
list(LENGTH zips zip_count)
if(zip_count EQUAL 0)
    message(FATAL_ERROR "cpack produced no ZIP archive in ${package_dir}")
endif()
list(GET zips 0 zip)

file(SIZE "${zip}" zip_size)
if(zip_size EQUAL 0)
    message(FATAL_ERROR "cpack produced an empty ZIP: ${zip}")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -E tar tf "${zip}"
    RESULT_VARIABLE r OUTPUT_VARIABLE listing ERROR_VARIABLE lerr)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "failed to list ZIP contents: ${lerr}")
endif()

foreach(entry
    "/bin/SandBox.exe"
    "/assets/shaders/MvpTriangle.vert.spv"
    "/assets/shaders/MvpTriangle.frag.spv"
    "/include/Sparrow/Foundation/Result.h"
    "/licenses/THIRD-PARTY-NOTICES.md"
    "/lib/cmake/SparrowEngine/SparrowEngineConfig.cmake"
    "/lib/cmake/SparrowEngine/SparrowEngineTargets.cmake")
    string(FIND "${listing}" "${entry}" pos)
    if(pos EQUAL -1)
        message(FATAL_ERROR "ZIP is missing entry '${entry}':\n${listing}")
    endif()
endforeach()
