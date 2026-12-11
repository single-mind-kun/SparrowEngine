add_executable(sparrow_build_system_smoke
    BuildSystemSmoke.cpp
)

target_compile_features(sparrow_build_system_smoke PRIVATE cxx_std_17)
target_link_libraries(sparrow_build_system_smoke
    PRIVATE
        sparrow::core
        sparrow::platform
)
sparrow_enable_warnings(sparrow_build_system_smoke)

add_test(
    NAME sparrow.build-system-smoke
    COMMAND sparrow_build_system_smoke
)
set_tests_properties(sparrow.build-system-smoke PROPERTIES LABELS "unit;smoke")

add_test(
    NAME sparrow.no-global-build-commands
    COMMAND
        ${CMAKE_COMMAND}
        -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckNoGlobalBuildCommands.cmake
)
set_tests_properties(sparrow.no-global-build-commands PROPERTIES LABELS "architecture;smoke")

add_executable(sparrow_foundation_headers
    Foundation/FoundationHeaderTests.cpp
)

target_compile_features(sparrow_foundation_headers PRIVATE cxx_std_17)
target_link_libraries(sparrow_foundation_headers
    PRIVATE
        sparrow::foundation
)
sparrow_enable_warnings(sparrow_foundation_headers)

add_test(
    NAME foundation.headers
    COMMAND sparrow_foundation_headers
)
set_tests_properties(foundation.headers PROPERTIES LABELS "unit;smoke")

add_executable(sparrow_foundation_tests
    Foundation/ResultTests.cpp
    TestSupport/TestMain.cpp
)

target_compile_features(sparrow_foundation_tests PRIVATE cxx_std_17)
target_link_libraries(sparrow_foundation_tests
    PRIVATE
        sparrow::foundation
)
sparrow_enable_warnings(sparrow_foundation_tests)

add_test(
    NAME foundation.result
    COMMAND sparrow_foundation_tests
)
set_tests_properties(foundation.result PROPERTIES LABELS "unit;smoke")

add_executable(sparrow_foundation_log_tests
    Foundation/LogTests.cpp
    TestSupport/TestMain.cpp
)

target_compile_features(sparrow_foundation_log_tests PRIVATE cxx_std_17)
target_link_libraries(sparrow_foundation_log_tests
    PRIVATE
        sparrow::foundation
)
sparrow_enable_warnings(sparrow_foundation_log_tests)

add_test(
    NAME foundation.log
    COMMAND sparrow_foundation_log_tests
)
set_tests_properties(foundation.log PROPERTIES LABELS "unit")
