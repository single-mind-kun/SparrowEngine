add_library(sparrow_renderer STATIC
    Private/Renderer.cpp
    Private/Passes/TrianglePass.cpp
)
add_library(sparrow::renderer ALIAS sparrow_renderer)

target_compile_features(sparrow_renderer PUBLIC cxx_std_17)

target_include_directories(sparrow_renderer
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

target_link_libraries(sparrow_renderer
    PUBLIC
        sparrow::rhi
)

sparrow_enable_warnings(sparrow_renderer)
