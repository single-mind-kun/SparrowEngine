# Installs SparrowEngine and builds + runs a minimal external consumer that
# `find_package(SparrowEngine)`s the installed package, proving the exported
# public SDK targets (foundation/core/rhi/renderer) are usable without the
# private Vulkan backend.
if(NOT DEFINED SPARROW_BINARY_DIR OR NOT DEFINED SPARROW_SOURCE_DIR OR NOT DEFINED CONFIG)
    message(FATAL_ERROR "SPARROW_BINARY_DIR, SPARROW_SOURCE_DIR and CONFIG are required")
endif()

set(prefix "${SPARROW_BINARY_DIR}/_install-consumer/${CONFIG}")
file(REMOVE_RECURSE "${prefix}")

execute_process(COMMAND "${CMAKE_COMMAND}" --install "${SPARROW_BINARY_DIR}" --config "${CONFIG}" --prefix "${prefix}"
    RESULT_VARIABLE r OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "install failed:\n${out}\n${err}")
endif()

set(consumer_build "${SPARROW_BINARY_DIR}/_install-consumer-build/${CONFIG}")
file(REMOVE_RECURSE "${consumer_build}")

execute_process(COMMAND "${CMAKE_COMMAND}"
    -S "${SPARROW_SOURCE_DIR}/Tests/Install/consumer"
    -B "${consumer_build}"
    "-DCMAKE_PREFIX_PATH=${prefix}"
    RESULT_VARIABLE r OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "consumer configure failed:\n${out}\n${err}")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" --build "${consumer_build}" --config "${CONFIG}"
    RESULT_VARIABLE r OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "consumer build failed:\n${out}\n${err}")
endif()

execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${consumer_build}" -C "${CONFIG}" --output-on-failure
    RESULT_VARIABLE r OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "consumer run failed:\n${out}\n${err}")
endif()
