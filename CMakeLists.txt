cmake_minimum_required(VERSION 3.26)

project(SparrowEngine VERSION 0.1.0 LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(SparrowWarnings)
include(SparrowShaders)
include(GNUInstallDirs)
include(CTest)
sparrow_find_glslc()

option(SPARROW_BUILD_SAMPLES "Build SparrowEngine samples" ON)
option(SPARROW_BUILD_EDITOR "Build SparrowEngine editor" OFF)

set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

foreach(config_name IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${config_name}" config_name_upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/bin/${config_name}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
endforeach()

add_subdirectory(Foundation)
add_subdirectory(Core/RHI)
add_subdirectory(Core/Renderer)
add_subdirectory(Platform)
add_subdirectory(Core)
add_subdirectory(Core/Backends/Vulkan)
add_subdirectory(Resource/Shaders)

if(SPARROW_BUILD_EDITOR)
    add_subdirectory(Editor)
endif()

if(SPARROW_BUILD_SAMPLES)
    add_subdirectory(Sample)
endif()

if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()

# --- Install layout & packaging (P1.C17) ---
#
# Public SDK surface (foundation/core/rhi/renderer) is exported under the
# `SparrowEngineTargets` export set so a minimal consumer can `find_package`.
# platform (GLFW) and backend_vulkan (Vulkan) are installed as static archives
# for structural completeness but intentionally NOT exported: their private
# runtime dependencies must not leak into the public package.

include(CMakePackageConfigHelpers)

install(EXPORT SparrowEngineTargets
    NAMESPACE sparrow::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SparrowEngine)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparrowEngineConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/SparrowEngineConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SparrowEngine)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/SparrowEngineConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/SparrowEngineConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/SparrowEngineConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SparrowEngine)

# Third-party licenses and notices.
install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/External/glfw/LICENSE.md"
    DESTINATION licenses/glfw)
install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/External/spdlog/fmt/bundled/fmt.license.rst"
    DESTINATION licenses/fmt)
install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/Resource/Licenses/THIRD-PARTY-NOTICES.md"
    DESTINATION licenses)

# CPack: a relocatable Windows ZIP whose contents mirror the Release install
# layout, wrapped in a top-level SparrowEngine-<version> directory.
set(CPACK_PACKAGE_NAME "SparrowEngine")
set(CPACK_PACKAGE_VENDOR "SparrowEngine")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "SparrowEngine MVP (Phase 1) deployable package")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "SparrowEngine-${PROJECT_VERSION}")
set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_FILE_NAME "SparrowEngine-${PROJECT_VERSION}-Windows-x64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
