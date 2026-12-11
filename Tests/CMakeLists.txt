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
