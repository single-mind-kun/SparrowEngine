add_library(sparrow_platform
    Private/SpLog.cpp
    Private/GLFW/GlfwRuntime.cpp
    Private/GLFW/GlfwWindow.cpp
    Private/GLFW/RegisterGlfwWindowBackend.cpp
)
add_library(sparrow::platform ALIAS sparrow_platform)

target_compile_features(sparrow_platform PUBLIC cxx_std_17)

target_include_directories(sparrow_platform
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)
target_include_directories(sparrow_platform SYSTEM
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/External>"
)

target_compile_definitions(sparrow_platform
    PUBLIC
        $<$<PLATFORM_ID:Windows>:SP_ENGINE_PLATFORM_WIN32>
        $<$<PLATFORM_ID:Darwin>:SP_ENGINE_PLATFORM_MACOS>
        $<$<PLATFORM_ID:Linux>:SP_ENGINE_PLATFORM_LINUX>
)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build GLFW documentation" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "Build GLFW tests" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Build GLFW examples" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "Generate GLFW installation target" FORCE)
add_subdirectory(External/glfw)

target_link_libraries(sparrow_platform
    PUBLIC
        sparrow::foundation
    PRIVATE
        glfw
)

sparrow_enable_warnings(sparrow_platform)

# Installed for structural completeness (SandBox links it statically), but not
# exported: its private GLFW dependency must not leak into the public package.
install(TARGETS sparrow_platform
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY Public/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
