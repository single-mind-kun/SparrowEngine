# Verifies the installed tree has the required P1.C17 layout:
#   bin (runtime), lib (archives + CMake package), include (public headers),
#   assets (compiled shaders), licenses (third-party notices).
if(NOT DEFINED SPARROW_BINARY_DIR OR NOT DEFINED CONFIG)
    message(FATAL_ERROR "SPARROW_BINARY_DIR and CONFIG are required")
endif()

set(prefix "${SPARROW_BINARY_DIR}/_install/${CONFIG}")
file(REMOVE_RECURSE "${prefix}")

execute_process(COMMAND "${CMAKE_COMMAND}" --install "${SPARROW_BINARY_DIR}" --config "${CONFIG}" --prefix "${prefix}"
    RESULT_VARIABLE r OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "install failed:\n${out}\n${err}")
endif()

# Public headers (both `Sparrow/...` and the legacy top-level `SpApplication.h`/`SpLog.h`).
set(required_files
    "bin/SandBox.exe"
    "lib/cmake/SparrowEngine/SparrowEngineConfig.cmake"
    "lib/cmake/SparrowEngine/SparrowEngineConfigVersion.cmake"
    "lib/cmake/SparrowEngine/SparrowEngineTargets.cmake"
    "include/Sparrow/Foundation/Result.h"
    "include/Sparrow/Foundation/Log.h"
    "include/Sparrow/RHI/Types.h"
    "include/Sparrow/RHI/Backend.h"
    "include/Sparrow/Renderer/Renderer.h"
    "include/Sparrow/Platform/NativeWindowHandle.h"
    "include/Sparrow/Vulkan/RegisterVulkanBackend.h"
    "include/Sparrow/ThirdParty/fmt/bundled/format.h"
    "assets/shaders/MvpTriangle.vert.spv"
    "assets/shaders/MvpTriangle.frag.spv"
    "licenses/glfw/LICENSE.md"
    "licenses/fmt/fmt.license.rst"
    "licenses/THIRD-PARTY-NOTICES.md"
)
foreach(f IN LISTS required_files)
    if(NOT EXISTS "${prefix}/${f}")
        message(FATAL_ERROR "installed file missing: ${prefix}/${f}")
    endif()
endforeach()

# Static archives for every first-party library.
foreach(lib sparrow_foundation sparrow_core sparrow_rhi sparrow_renderer sparrow_platform sparrow_backend_vulkan)
    if(NOT EXISTS "${prefix}/lib/${lib}.lib")
        message(FATAL_ERROR "installed archive missing: ${prefix}/lib/${lib}.lib")
    endif()
endforeach()
