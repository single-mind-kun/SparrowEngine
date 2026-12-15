# Sparrow shader build helpers: locate glslc and compile GLSL to SPIR-V.

function(sparrow_find_glslc)
    find_program(SPARROW_GLSLC_EXECUTABLE
        NAMES glslc
        HINTS "$ENV{VULKAN_SDK}/Bin"
        DOC "Path to the glslc shader compiler from the Vulkan SDK"
    )
    if(NOT SPARROW_GLSLC_EXECUTABLE OR NOT EXISTS "${SPARROW_GLSLC_EXECUTABLE}")
        message(FATAL_ERROR "glslc from Vulkan SDK was not found: ${SPARROW_GLSLC_EXECUTABLE}. Install the Vulkan SDK or set SPARROW_GLSLC_EXECUTABLE.")
    endif()
endfunction()

# sparrow_compile_shader(<source> <stage> <output>)
# Declares a custom command that compiles one GLSL source to SPIR-V.
function(sparrow_compile_shader SOURCE STAGE OUTPUT)
    add_custom_command(
        OUTPUT "${OUTPUT}"
        COMMAND "${SPARROW_GLSLC_EXECUTABLE}" --target-env=vulkan1.3 --target-spv=spv1.6 "-fshader-stage=${STAGE}" -o "${OUTPUT}" "${SOURCE}"
        DEPENDS "${SOURCE}"
        VERBATIM
        COMMENT "Compiling ${SOURCE} to ${STAGE} SPIR-V"
    )
endfunction()
