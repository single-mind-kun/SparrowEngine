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
