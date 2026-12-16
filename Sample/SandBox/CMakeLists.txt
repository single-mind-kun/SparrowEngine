find_package(Vulkan REQUIRED)

add_executable(SandBox
    Main.cpp
)

target_compile_features(SandBox PRIVATE cxx_std_17)
target_link_libraries(SandBox
    PRIVATE
        sparrow::core
        sparrow::platform
        sparrow::renderer
        sparrow::backend_vulkan
        sparrow::foundation
        Vulkan::Vulkan
)
sparrow_enable_warnings(SandBox)

install(TARGETS SandBox RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# Copy compiled SPIR-V into the runtime assets directory next to the SandBox.
add_dependencies(SandBox sparrow_shaders)
add_custom_command(TARGET SandBox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SandBox>/assets/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SPARROW_SHADER_STAGING_DIR}/MvpTriangle.vert.spv"
        "$<TARGET_FILE_DIR:SandBox>/assets/shaders/MvpTriangle.vert.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SPARROW_SHADER_STAGING_DIR}/MvpTriangle.frag.spv"
        "$<TARGET_FILE_DIR:SandBox>/assets/shaders/MvpTriangle.frag.spv"
)
