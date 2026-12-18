add_library(sparrow_rhi STATIC
    Private/BackendRegistry.cpp
    Private/BindingLayout.cpp
    Private/RenderingCommands.cpp
    Private/ResourceBinding.cpp
    Private/ResourceBarrier.cpp
    Private/ResourceView.cpp
    Private/Sampler.cpp
    Private/Texture.cpp
    Private/UploadQueue.cpp
)
add_library(sparrow::rhi ALIAS sparrow_rhi)

target_compile_features(sparrow_rhi PUBLIC cxx_std_17)

target_include_directories(sparrow_rhi
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
        "$<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/Platform/Public>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

target_link_libraries(sparrow_rhi
    PUBLIC
        sparrow::foundation
)

sparrow_enable_warnings(sparrow_rhi)

set_target_properties(sparrow_rhi PROPERTIES EXPORT_NAME rhi)
install(TARGETS sparrow_rhi
    EXPORT SparrowEngineTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY Public/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
