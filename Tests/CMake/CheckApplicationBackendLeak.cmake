if(NOT DEFINED SPARROW_SOURCE_DIR)
    message(FATAL_ERROR "SPARROW_SOURCE_DIR is required")
endif()

# Application 层不得包含 Vulkan 头、Vk 类型或具体 Backend 类。
file(GLOB_RECURSE sources
    "${SPARROW_SOURCE_DIR}/Sample/SandBox/*.cpp"
    "${SPARROW_SOURCE_DIR}/Sample/SandBox/*.h"
)
foreach(source IN LISTS sources)
    file(READ "${source}" content)
    string(REGEX MATCH "#include[^\n]*vulkan|\\bVk[A-Z]|SpVK|\\bVulkanBackend\\b|dynamic_cast" leaked "${content}")
    if(NOT leaked STREQUAL "")
        message(FATAL_ERROR "${source} leaks backend type: ${leaked}")
    endif()
endforeach()
