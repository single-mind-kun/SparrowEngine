set(SPARROW_SHADER_STAGING_DIR "${CMAKE_BINARY_DIR}/shaders" CACHE INTERNAL "")

sparrow_compile_shader(
    "${CMAKE_CURRENT_SOURCE_DIR}/MvpTriangle.vert"
    vert
    "${SPARROW_SHADER_STAGING_DIR}/MvpTriangle.vert.spv"
)
sparrow_compile_shader(
    "${CMAKE_CURRENT_SOURCE_DIR}/MvpTriangle.frag"
    frag
    "${SPARROW_SHADER_STAGING_DIR}/MvpTriangle.frag.spv"
)

add_custom_target(sparrow_shaders DEPENDS
    "${SPARROW_SHADER_STAGING_DIR}/MvpTriangle.vert.spv"
    "${SPARROW_SHADER_STAGING_DIR}/MvpTriangle.frag.spv"
)

# Install the compiled SPIR-V into the relocatable `assets/shaders` directory.
# The staging outputs exist after the build (SandBox depends on sparrow_shaders).
install(FILES
    "${SPARROW_SHADER_STAGING_DIR}/MvpTriangle.vert.spv"
    "${SPARROW_SHADER_STAGING_DIR}/MvpTriangle.frag.spv"
    DESTINATION assets/shaders)
