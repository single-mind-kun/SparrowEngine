# Installs SparrowEngine, deletes a required shader, and runs SandBox. The app
# must exit with the init-failure code (3) and report the missing relative asset
# path on stderr.
if(NOT DEFINED SPARROW_BINARY_DIR OR NOT DEFINED CONFIG)
    message(FATAL_ERROR "SPARROW_BINARY_DIR and CONFIG are required")
endif()

set(prefix "${SPARROW_BINARY_DIR}/_install-missing-asset/${CONFIG}")
file(REMOVE_RECURSE "${prefix}")

execute_process(COMMAND "${CMAKE_COMMAND}" --install "${SPARROW_BINARY_DIR}" --config "${CONFIG}" --prefix "${prefix}"
    RESULT_VARIABLE r OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "install failed:\n${out}\n${err}")
endif()

set(sandbox "${prefix}/bin/SandBox.exe")
if(NOT EXISTS "${sandbox}")
    message(FATAL_ERROR "installed SandBox missing: ${sandbox}")
endif()

file(REMOVE "${prefix}/assets/shaders/MvpTriangle.vert.spv")
if(EXISTS "${prefix}/assets/shaders/MvpTriangle.vert.spv")
    message(FATAL_ERROR "failed to remove shader for missing-asset test")
endif()

execute_process(COMMAND "${sandbox}" --frames 1
    WORKING_DIRECTORY "${prefix}"
    RESULT_VARIABLE r OUTPUT_VARIABLE out ERROR_VARIABLE err)

if(r EQUAL 0)
    message(FATAL_ERROR "SandBox unexpectedly succeeded with a missing shader")
endif()
if(NOT r EQUAL 3)
    message(FATAL_ERROR "expected exit 3 (init failure) for missing shader, got ${r}:\n${out}\n${err}")
endif()

string(FIND "${err}" "MvpTriangle.vert.spv" pos)
if(pos EQUAL -1)
    message(FATAL_ERROR "missing-asset diagnostic did not name the relative shader path:\n${err}")
endif()
