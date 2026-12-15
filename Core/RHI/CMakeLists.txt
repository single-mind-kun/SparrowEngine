add_library(sparrow_rhi STATIC
    Private/BackendRegistry.cpp
)
add_library(sparrow::rhi ALIAS sparrow_rhi)

target_compile_features(sparrow_rhi PUBLIC cxx_std_17)

target_include_directories(sparrow_rhi
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
        "$<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/Platform/Public>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

target_link_libraries(sparrow_rhi
    PUBLIC
        sparrow::foundation
)

sparrow_enable_warnings(sparrow_rhi)
