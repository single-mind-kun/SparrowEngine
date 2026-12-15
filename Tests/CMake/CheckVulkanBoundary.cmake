if(NOT DEFINED SPARROW_SOURCE_DIR)
    message(FATAL_ERROR "SPARROW_SOURCE_DIR is required")
endif()

# Vulkan 类型不得泄漏进 RHI/Platform 公共头。扫描这两个目录。
set(scan_dirs
    "${SPARROW_SOURCE_DIR}/Core/RHI/Public"
    "${SPARROW_SOURCE_DIR}/Platform/Public"
)

foreach(dir IN LISTS scan_dirs)
    file(GLOB_RECURSE headers "${dir}/*.h")
    foreach(header IN LISTS headers)
        file(READ "${header}" content)
        string(REGEX MATCH "#include.*vulkan|\\bVk[A-Z]|GLFW|ID3D12|MTL[A-Z]" leaked "${content}")
        if(NOT leaked STREQUAL "")
            message(FATAL_ERROR "${header} leaks backend type: ${leaked}")
        endif()
    endforeach()
endforeach()
