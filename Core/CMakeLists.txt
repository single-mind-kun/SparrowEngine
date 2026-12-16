add_library(sparrow_core
    Private/SpApplication.cpp
)
add_library(sparrow::core ALIAS sparrow_core)

target_compile_features(sparrow_core PUBLIC cxx_std_17)
target_include_directories(sparrow_core
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

target_link_libraries(sparrow_core
    PUBLIC
        sparrow::foundation
)

sparrow_enable_warnings(sparrow_core)

set_target_properties(sparrow_core PROPERTIES EXPORT_NAME core)
install(TARGETS sparrow_core
    EXPORT SparrowEngineTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY Public/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
