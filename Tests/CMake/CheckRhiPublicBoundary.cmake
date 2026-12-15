if(NOT DEFINED SPARROW_SOURCE_DIR)
    message(FATAL_ERROR "SPARROW_SOURCE_DIR is required")
endif()

# 后端类型泄漏扫描：RHI 公共头不得包含 Vulkan/D3D12/Metal/GLFW 类型。
# 使用类型前缀（Vk[A-Z]、ID3D12、MTL[A-Z]、GLFW）而非后端名，避免与
# GraphicsBackend 枚举值（Vulkan/D3D12/Metal）误匹配。
file(GLOB_RECURSE rhi_public_headers "${SPARROW_SOURCE_DIR}/Core/RHI/Public/*.h")
foreach(header IN LISTS rhi_public_headers)
    file(READ "${header}" content)
    string(REGEX MATCH "#include.*vulkan|\\bVk[A-Z]|GLFW|ID3D12|MTL[A-Z]" leaked "${content}")
    if(NOT leaked STREQUAL "")
        message(FATAL_ERROR "${header} leaks backend type: ${leaked}")
    endif()
endforeach()
