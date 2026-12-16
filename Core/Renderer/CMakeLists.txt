add_library(sparrow_renderer STATIC
    Private/Renderer.cpp
    Private/Passes/TrianglePass.cpp
)
add_library(sparrow::renderer ALIAS sparrow_renderer)

target_compile_features(sparrow_renderer PUBLIC cxx_std_17)

target_include_directories(sparrow_renderer
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

target_link_libraries(sparrow_renderer
    PUBLIC
        sparrow::rhi
)

sparrow_enable_warnings(sparrow_renderer)

set_target_properties(sparrow_renderer PROPERTIES EXPORT_NAME renderer)
install(TARGETS sparrow_renderer
    EXPORT SparrowEngineTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY Public/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
